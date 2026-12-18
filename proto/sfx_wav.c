/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Prototype sur le Mac : fait jouer le moteur SFX (firmware/src/eng_sfx.c) et écrit des fichiers WAV.
 * La phrase jouée dépend du patch du preset : FM -> arpège, BP -> cris, MOD ou bruit -> notes longues, sinon acid.
 * Aucun lien avec le firmware ni le FM-1 : un hôte minimal inspiré de firmware/engines/tests/fe_host.c
 * (Felucca-Engines, MIT). Le moteur est inclus tel quel : le même fichier ira ensuite dans le firmware.
 *
 *   proto/sfx_run.sh      (génère les tables, compile, écrit les .wav dans build/proto/sfx/)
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
/* la mémoire des parties (engine_t.mem), comme firmware/src/engines.c */
#define ENG_MEM_PART 12888u
static union {
    uint32_t align;
    uint8_t b[ENG_MEM_PART];
} eng_mem[NPART];
#define ENG_MEM(p) ((void *)eng_mem[p].b)
#define ENG_MEM_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")
#include "../firmware/src/eng_sfx.c"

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
static const note_t PHRASE_METAL[] = {                 /* un arpège do majeur, puis un accord plus doux */
    {0.0f, 0.4f, 48, 110}, {0.5f, 0.9f, 52, 110}, {1.0f, 1.4f, 55, 110}, {1.5f, 1.9f, 60, 110},
    {2.1f, 3.3f, 48, 70}, {2.1f, 3.3f, 55, 70}, {2.1f, 3.3f, 64, 70},
};
/* SCRCH : coups courts (doubles croches à 140 BPM = 0,107 s), aigus ; deux notes tenues (2,1 s et 3 s) */
static const note_t PHRASE_SCREECH[] = {
    {0.000f, 0.06f, 72, 120}, {0.321f, 0.38f, 72, 100}, {0.428f, 0.49f, 79, 110}, {0.857f, 0.92f, 84, 127},
    {1.071f, 1.13f, 74, 90}, {1.285f, 1.35f, 72, 120}, {1.714f, 1.78f, 86, 127}, {1.821f, 1.88f, 79, 100},
    {2.142f, 2.45f, 60, 127}, {2.571f, 2.63f, 96, 127}, {3.000f, 3.60f, 77, 127},
};
/* ACID : un riff en doubles croches à 140 BPM (0,107 s), aigu (do 5 .. do 7), deux mesures ;
 * accents (vélocité 127) sur les pas 3, 7 et 14, les autres à 90 */
static const note_t PHRASE_ACID[] = {
    {0.000f, 0.080f, 72, 90}, {0.107f, 0.187f, 72, 90}, {0.214f, 0.294f, 84, 127}, {0.321f, 0.401f, 72, 90},
    {0.429f, 0.509f, 75, 90}, {0.536f, 0.616f, 72, 90}, {0.643f, 0.723f, 87, 127}, {0.750f, 0.830f, 72, 90},
    {0.857f, 0.937f, 70, 90}, {0.964f, 1.044f, 72, 90}, {1.071f, 1.151f, 84, 90}, {1.179f, 1.259f, 79, 90},
    {1.286f, 1.366f, 72, 90}, {1.393f, 1.473f, 96, 127}, {1.500f, 1.580f, 72, 90}, {1.607f, 1.687f, 75, 90},
    {1.714f, 1.794f, 72, 90}, {1.821f, 1.901f, 72, 90}, {1.929f, 2.009f, 84, 127}, {2.036f, 2.116f, 72, 90},
    {2.143f, 2.223f, 75, 90}, {2.250f, 2.330f, 72, 90}, {2.357f, 2.437f, 87, 127}, {2.464f, 2.544f, 72, 90},
    {2.571f, 2.651f, 70, 90}, {2.679f, 2.759f, 72, 90}, {2.786f, 2.866f, 84, 90}, {2.893f, 2.973f, 79, 90},
    {3.000f, 3.080f, 72, 90}, {3.107f, 3.187f, 96, 127}, {3.214f, 3.294f, 72, 90}, {3.321f, 3.401f, 75, 90},
};
/* FX (MOD, bruit) : trois notes, la dernière longue (2,6 s : la montée de RISER) */
static const note_t PHRASE_FX[] = {
    {0.0f, 0.5f, 72, 110}, {0.7f, 1.3f, 79, 127}, {1.5f, 4.1f, 72, 100},
};
#define SECONDS 4.6f

typedef struct { int32_t peak, vpeak; uint32_t clipped, nonzero, total; } stats_t;

/* joue la phrase avec un preset ; écrit les échantillons 16 bits dans buf (taille nmax), rend leur nombre */
static uint32_t play(const engine_t *e, const preset_t *pr, const sfx_patch_t *pa, int16_t *buf, uint32_t nmax,
                     stats_t *st)
{
    track_t *t = &trk[0];
    int32_t last[NVOICE] = {0}, out[CTL], vout[CTL];
    const note_t *phrase = PHRASE_ACID;
    uint32_t nnotes = NELEM(PHRASE_ACID);
    if (pa->wave == SFX_FM) {
        phrase = PHRASE_METAL;
        nnotes = NELEM(PHRASE_METAL);
    } else if (pa->ftype == SFX_BP) {
        phrase = PHRASE_SCREECH;
        nnotes = NELEM(PHRASE_SCREECH);
    } else if (pa->mod_type != SFX_MOD_OFF || pa->wave == SFX_NOISE || pa->noise) {
        phrase = PHRASE_FX;
        nnotes = NELEM(PHRASE_FX);
    }
    int8_t held[64];                                    /* la voix de chaque note, -1 = pas encore / finie */
    uint32_t nblk = (uint32_t)(SECONDS * FS) / CTL, b, i, k, n = 0, age = 0;
    memset(t, 0, sizeof *t);
    memset(eng_mem, 0, sizeof eng_mem);                 /* comme un passage sur SFX : la mémoire de la piste à zéro */
    sfx_patch_write(0, pa);                             /* ce que fera l'interface au chargement du preset */
    memset(held, -1, sizeof held);
    for (k = 0; k < 8u; k++)
        t->p[P_E0 + k] = pr->e[k];
    for (b = 0; b < nblk && n + CTL <= nmax; b++) {
        float now = (float)(b * CTL) / FS;
        for (k = 0; k < nnotes; k++) {
            const note_t *nt = &phrase[k];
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
        if (e->block)
            e->block(t);                                /* une fois par bloc, avant les voix (recopie du patch) */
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
    const engine_t *e = &ENG_SFX;
    uint32_t per = (uint32_t)(SECONDS * FS) + CTL, gap = FS / 3u, j, n, all_n = 0;
    int16_t *one = calloc(per, sizeof *one), *all = calloc((per + gap) * e->npresets, sizeof *all);
    char path[1024];
    int ok = 1;
    if (!one || !all)
        return 1;
    for (j = 0; j < e->npresets; j++) {
        stats_t st = {0, 0, 0, 0, 0};
        n = play(e, &e->presets[j], &SFX_PATCHES[j], one, per, &st);
        snprintf(path, sizeof path, "%s/sfx_%u_%s.wav", dir, j + 1u, e->presets[j].name);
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
    snprintf(path, sizeof path, "%s/sfx_tous.wav", dir);
    ok &= write_wav(path, all, all_n);
    printf("-> %s/  (%u presets, puis sfx_tous.wav)\n", dir, (unsigned)e->npresets);

    free(one);
    free(all);
    return ok ? 0 : 1;
}
