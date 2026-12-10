/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Prototype sur le Mac : fait jouer le moteur FM2 (firmware/src/eng_fm2.c) et écrit des fichiers WAV.
 * Aucun lien avec le firmware ni le FM-1 : un hôte minimal inspiré de firmware/engines/tests/fe_host.c
 * (Felucca-Engines, MIT). Le moteur est inclus tel quel : le même fichier ira ensuite dans le firmware.
 *
 *   proto/fm2_run.sh      (génère les tables, compile, écrit les .wav dans build/proto/fm2/)
 *
 * L'hôte fait ce que fait le firmware autour d'un moteur, en très simplifié : il alloue les voix,
 * calcule une enveloppe ADSR par bloc de CTL échantillons, appelle note_on() et render(), additionne
 * les voix. Il n'y a ni effets, ni limiteur de sortie : le mix est seulement divisé par 4 et saturé en
 * 16 bits ; le programme compte les échantillons saturés. Il mesure aussi la crête de chaque voix seule :
 * elle doit rester sous VOICE_FS (24000), le niveau qu'une voix ne dépasse pas dans le firmware. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NVOICE 8
#define NPART 4
#include "fe_tables.h"                                  /* FS, CTL, SINE, pitch_inc() (gen_engine_tables.py) */
#include "../firmware/engines/src/felucca_engine.h"

enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_COUNT };
typedef struct track {
    int16_t p[P_COUNT];
    voice_t v[NVOICE];
} track_t;
static track_t trk[NPART];

#include "../firmware/engines/src/dsp.c"
#include "../firmware/src/eng_fm2.c"

/* ------------------------------------------------------------ l'ADSR --- */
/* par bloc, en Q24 ; temps en blocs (1 bloc = CTL / FS = 0,73 ms) : 1 + p^2 / 8, de 1 bloc à ~1,5 s */
static int32_t adsr_blocks(int32_t p) { return 1 + p * p / 8; }

static int32_t env_tick(const preset_t *pr, voice_t *v)
{
    int32_t sus = pr->env[2] * 132104;                  /* 0..127 -> Q24 */
    switch (v->stage) {
    case 1:                                             /* attaque linéaire */
        v->env += (1 << 24) / adsr_blocks(pr->env[0]);
        if (v->env >= 1 << 24) {
            v->env = 1 << 24;
            v->stage = 2;
        }
        break;
    case 2:                                             /* decay exponentiel vers le sustain */
        v->env += (sus - v->env) / adsr_blocks(pr->env[1]);
        break;
    case 3:                                             /* release exponentiel */
        v->env -= v->env / adsr_blocks(pr->env[3]) + 1;
        if (v->env <= (1 << 24) / 2000) {               /* -66 dB : la voix s'arrête */
            v->env = 0;
            v->stage = 0;
            v->active = 0;
        }
        break;
    default:
        break;
    }
    return v->env >> 9;                                 /* Q15 */
}

/* ------------------------------------------------------- la partition --- */
typedef struct { float t_on, t_off; uint8_t note, vel; } note_t;
static const note_t PHRASE[] = {                       /* un arpège do majeur, puis un accord plus doux */
    {0.0f, 0.4f, 48, 110}, {0.5f, 0.9f, 52, 110}, {1.0f, 1.4f, 55, 110}, {1.5f, 1.9f, 60, 110},
    {2.1f, 3.3f, 48, 70}, {2.1f, 3.3f, 55, 70}, {2.1f, 3.3f, 64, 70},
};
#define SECONDS 4.6f

typedef struct { int32_t peak, vpeak; uint32_t clipped, nonzero, total; } stats_t;

/* joue la phrase avec un preset ; écrit les échantillons 16 bits dans buf (taille nmax), rend leur nombre */
static uint32_t play(const engine_t *e, const preset_t *pr, int16_t *buf, uint32_t nmax, stats_t *st)
{
    track_t *t = &trk[0];
    int32_t last[NVOICE] = {0}, out[CTL], vout[CTL];
    int8_t held[NELEM(PHRASE)];                         /* la voix de chaque note, -1 = pas encore / finie */
    uint32_t nblk = (uint32_t)(SECONDS * FS) / CTL, b, i, k, n = 0, age = 0;
    memset(t, 0, sizeof *t);
    memset(held, -1, sizeof held);
    for (k = 0; k < 8u; k++)
        t->p[P_E0 + k] = pr->e[k];
    for (b = 0; b < nblk && n + CTL <= nmax; b++) {
        float now = (float)(b * CTL) / FS;
        for (k = 0; k < NELEM(PHRASE); k++) {
            const note_t *nt = &PHRASE[k];
            if (held[k] < 0 && now >= nt->t_on && now < nt->t_on + (float)CTL / FS) {   /* note on */
                uint32_t j;
                for (j = 0; j < NVOICE && t->v[j].active; j++)
                    ;
                if (j == NVOICE)
                    continue;                           /* plus de voix libre : la note est perdue */
                voice_t *v = &t->v[j];
                memset(v, 0, sizeof *v);
                v->note = nt->note;
                v->vel = nt->vel;
                v->gate = v->active = 1;
                v->stage = 1;
                v->age = ++age;
                v->pitch16 = v->pitch_cur = nt->note * 16;   /* hauteur en 1/16 de demi-ton */
                e->note_on(t, v);
                last[j] = 0;
                held[k] = (int8_t)j;
            } else if (held[k] >= 0 && now >= nt->t_off) {   /* note off : la voix passe en release */
                voice_t *v = &t->v[held[k]];
                v->gate = 0;
                if (v->stage)
                    v->stage = 3;
                held[k] = -2;                           /* finie (ne redémarre pas) */
            }
        }
        memset(out, 0, sizeof out);
        for (k = 0; k < NVOICE; k++) {
            voice_t *v = &t->v[k];
            vmod_t m;
            int32_t a;
            if (!v->active)
                continue;
            a = env_tick(pr, v);
            if (!v->active)
                continue;
            memset(&m, 0, sizeof m);
            m.pitch16 = v->pitch16;
            m.inc = pitch_inc((uint32_t)clamp(v->pitch16, 0, 2047));
            m.amp0 = last[k];                           /* rampe de volume sur le bloc : pas de clic */
            m.amp1 = a;
            m.envq15 = a;
            m.cutoff = 0;
            m.shape = 64 << 8;                          /* neutre : pas de LFO / matrice */
            last[k] = a;
            memset(vout, 0, sizeof vout);               /* la voix seule, pour mesurer sa crête */
            e->render(t, v, vout, CTL, &m);
            for (i = 0; i < CTL; i++) {
                int32_t va = vout[i] < 0 ? -vout[i] : vout[i];
                if (va > st->vpeak)
                    st->vpeak = va;
                out[i] += vout[i];
            }
        }
        for (i = 0; i < CTL; i++) {
            int32_t s = out[i] / 4, a = out[i] < 0 ? -out[i] : out[i];
            if (a > st->peak)
                st->peak = a;
            if (s > 32767 || s < -32768)
                st->clipped++;
            if (out[i])
                st->nonzero++;
            buf[n++] = (int16_t)clamp(s, -32768, 32767);
        }
    }
    st->total += n;
    return n;
}

/* ------------------------------------------------------------ le WAV --- */
static void put16(FILE *f, uint32_t x) { fputc((int)(x & 255u), f); fputc((int)(x >> 8 & 255u), f); }
static void put32(FILE *f, uint32_t x) { put16(f, x & 0xFFFFu); put16(f, x >> 16); }

static int write_wav(const char *path, const int16_t *s, uint32_t n)
{
    FILE *f = fopen(path, "wb");
    uint32_t i;
    if (!f)
        return 0;
    fwrite("RIFF", 1, 4, f);
    put32(f, 36u + n * 2u);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);                                       /* taille du bloc fmt */
    put16(f, 1);                                        /* PCM */
    put16(f, 1);                                        /* mono */
    put32(f, FS);
    put32(f, FS * 2u);                                  /* octets par seconde */
    put16(f, 2);                                        /* octets par trame */
    put16(f, 16);                                       /* bits par échantillon */
    fwrite("data", 1, 4, f);
    put32(f, n * 2u);
    for (i = 0; i < n; i++)
        put16(f, (uint16_t)s[i]);
    return fclose(f) == 0;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    const engine_t *e = &ENG_FM2;
    uint32_t per = (uint32_t)(SECONDS * FS) + CTL, gap = FS / 3u, j, n, all_n = 0;
    int16_t *one = calloc(per, sizeof *one), *all = calloc((per + gap) * e->npresets, sizeof *all);
    char path[1024];
    int ok = 1;
    if (!one || !all)
        return 1;
    for (j = 0; j < e->npresets; j++) {
        stats_t st = {0, 0, 0, 0, 0};
        n = play(e, &e->presets[j], one, per, &st);
        snprintf(path, sizeof path, "%s/fm2_%u_%s.wav", dir, j + 1u, e->presets[j].name);
        for (char *c = path + strlen(dir) + 1; *c; c++)   /* "E.PIANO" -> "E_PIANO", "FM BASS" -> "FM_BASS" */
            if (*c == ' ' || (*c == '.' && strcmp(c, ".wav")))
                *c = '_';
        ok &= write_wav(path, one, n);
        memcpy(all + all_n, one, n * sizeof *one);
        all_n += n + gap;                               /* (calloc : le silence entre deux presets est à zéro) */
        printf("%-8s crête d'une voix %5d / %d   mix %6d   saturés %u  %s\n", e->presets[j].name, st.vpeak,
               VOICE_FS, st.peak, st.clipped,
               !st.nonzero ? "SILENCE !" : st.vpeak > VOICE_FS ? "VOIX TROP FORTE !" : "ok");
        ok &= st.nonzero > 0 && st.vpeak <= VOICE_FS;
    }
    snprintf(path, sizeof path, "%s/fm2_tous.wav", dir);
    ok &= write_wav(path, all, all_n);
    printf("-> %s/  (%u presets, puis fm2_tous.wav)\n", dir, (unsigned)e->npresets);
    free(one);
    free(all);
    return ok ? 0 : 1;
}
