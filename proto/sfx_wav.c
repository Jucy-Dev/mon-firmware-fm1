/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Prototype sur le Mac : fait jouer le moteur SFX (firmware/src/eng_sfx.c) et écrit des fichiers WAV.
 * La phrase jouée dépend du patch du preset : FM -> arpège, BP -> cris, DELAY REL -> deux notes tenues puis
 * lâchées, autre DELAY -> deux notes tenues, LP à
 * DECAY >= 70 -> phrase lente, MOD ou bruit -> notes longues, sinon acid. WAH UP et WAH OPEN passent aussi par
 * une imitation du SLICER (voir SLICED), et quelques variantes sont rendues en plus (voir VARIANTS).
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
/* LENT (LP avec DECAY >= 70 : VOWEL, CRUSH, WAH) : croches à 140 BPM (0,214 s) puis deux notes tenues, pour entendre
 * le filtre bouger (les marches de CRUSH, la montée de WAH, les voyelles de VOWEL) ; le riff ACID est trop rapide */
static const note_t PHRASE_SLOW[] = {
    {0.000f, 0.180f, 60, 127}, {0.214f, 0.394f, 60, 90}, {0.429f, 0.609f, 72, 110}, {0.643f, 0.823f, 63, 90},
    {0.857f, 1.037f, 60, 127}, {1.071f, 1.251f, 67, 90}, {1.286f, 1.466f, 70, 110}, {1.500f, 1.680f, 72, 90},
    {1.800f, 2.900f, 60, 127}, {3.100f, 4.300f, 67, 110},
};
/* TENU (patch avec DELAY : WAH UP, WAH OPEN) : deux notes tenues ~2 s ; le sweep arrive DELAY après chaque début */
static const note_t PHRASE_HOLD[] = {
    {0.0f, 2.1f, 72, 120}, {2.3f, 4.4f, 67, 120},
};
/* LÂCHER (DELAY = REL : REL UP, REL OPEN) : deux notes tenues 1,5 s, lâchées à 1,5 s et 3,7 s ; le sweep suit
 * chaque lâcher, avec ~0,7 s de silence après pour entendre le relâchement */
static const note_t PHRASE_REL[] = {
    {0.0f, 1.5f, 72, 120}, {2.2f, 3.7f, 67, 120},
};
/* NAPPE (onde MASK avec MOD MORPH) : une mélodie lente et liée, puis un accord tenu ~2,5 s, pour entendre le son
 * évoluer pendant la note */
static const note_t PHRASE_PAD[] = {
    {0.00f, 0.55f, 72, 100}, {0.50f, 1.05f, 74, 100}, {1.00f, 1.80f, 76, 100}, {1.75f, 2.00f, 79, 90},
    {2.00f, 4.40f, 60, 100}, {2.00f, 4.40f, 67, 100}, {2.00f, 4.40f, 72, 100}, {2.00f, 4.40f, 76, 100},
};
#define SECONDS 4.6f

/* Le SLICER de la piste (firmware/src/slicer.c), imité ici pour les presets qui le demandent : GATE, motif 1
 * (x.x.x.x. : un pas ouvert, un fermé), pas de 1/32 à 140 BPM (FS x 60 / 140 / 8 = ~53,6 ms), DEPTH 100 % (un pas
 * fermé = silence). Le gain bouge d'au plus 1 / 128 par échantillon (SL_RAMP, 2,9 ms) comme dans slicer.c. Dans le
 * firmware, ce réglage est celui de la piste (SLICER > GATE, PAT 1, RATE 1/32, DEPTH), pas du preset. */
static const char *const SLICED[] = {"WAH UP", "WAH OPEN", "REL OPEN"};   /* REL UP, REL CRI, REL ZAP : sans */
#define SLICE_STEP ((uint32_t)FS * 60u / 140u / 8u)
#define SLICE_FULL 32768                                /* DEPTH 100 % (Q15) */

/* Variantes rendues en plus des presets (fichiers sfx_var_*.wav, hors sfx_tous.wav) : un preset avec un autre
 * réglage du SLICER, et éventuellement retouché (tweak : modifie une COPIE du preset et de son patch). Sert à
 * essayer des réglages avant d'écrire le preset retenu dans eng_sfx.c.
 * 5e tour (2026-12-21), REL UP / REL OPEN : « trop de vibration » -> sans découpage (LISSE, DEPTH 0) ou découpage
 *   léger (LEGER, DEPTH 40 % : un pas fermé baisse le son à 60 % au lieu de le couper).
 * 6e tour : trois essais retouchés (tweak) puis validés, écrits depuis dans eng_sfx.c : REL UP (sweep plus rapide),
 *   REL CRI et REL ZAP (base ACID HI).
 * 7e tour : REL OPEN gardé avec le découpage complet (le preset) et léger (cette variante) ; LISSE retiré. */
static const struct {
    const char *preset, *file;
    int32_t depth;
    void (*tweak)(preset_t *, sfx_patch_t *);
} VARIANTS[] = {
    {"REL OPEN", "REL_OPEN_LEGER", SLICE_FULL * 40 / 100, 0},
};

typedef struct { int32_t peak, vpeak; uint32_t clipped, nonzero, total; } stats_t;

/* joue la phrase avec un preset ; écrit les échantillons 16 bits dans buf (taille nmax), rend leur nombre */
/* slice : profondeur du SLICER imité (Q15) ; 0 = pas de SLICER */
static uint32_t play(const engine_t *e, const preset_t *pr, const sfx_patch_t *pa, int16_t *buf, uint32_t nmax,
                     stats_t *st, int32_t slice)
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
    } else if (pa->mod_delay == SFX_DELAY_REL) {
        phrase = PHRASE_REL;
        nnotes = NELEM(PHRASE_REL);
    } else if (pa->mod_delay) {
        phrase = PHRASE_HOLD;
        nnotes = NELEM(PHRASE_HOLD);
    } else if (pa->wave == SFX_MASK && (pa->mod_type == SFX_MOD_MORPH || pa->ratio >= 16)) {   /* + banque DOUCE */
        phrase = PHRASE_PAD;
        nnotes = NELEM(PHRASE_PAD);
    } else if (pa->wave == SFX_MASK && pa->mod_type == SFX_MOD_OFF && pa->ftype == SFX_LP && pr->e[3] >= 70) {
        phrase = PHRASE_METAL;                          /* MASK lent : arpège + accord, pour entendre le balayage */
        nnotes = NELEM(PHRASE_METAL);
    } else if (pa->ftype == SFX_LP && pr->e[3] >= 70) {
        phrase = PHRASE_SLOW;
        nnotes = NELEM(PHRASE_SLOW);
    } else if (pa->mod_type != SFX_MOD_OFF || pa->wave == SFX_NOISE || pa->noise) {
        phrase = PHRASE_FX;
        nnotes = NELEM(PHRASE_FX);
    }
    int8_t held[64];                                    /* la voix de chaque note, -1 = pas encore / finie */
    int32_t gain = 32768;                               /* SLICER imité (Q15) */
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
        if (slice) {
            for (i = 0; i < CTL; i++) {
                uint32_t pos = b * CTL + i;
                int32_t want = (pos / SLICE_STEP) & 1u ? 32768 - slice : 32768;   /* pas pair ouvert, impair fermé */
                gain += clamp(want - gain, -256, 256);              /* 32768 / 128 par échantillon */
                out[i] = (out[i] >> 7) * (gain >> 8);               /* 32 bits : out < 2^31 / 2^7 x 2^7 */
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
        int32_t slice = 0;
        for (uint32_t si = 0; si < NELEM(SLICED); si++)
            if (!strcmp(e->presets[j].name, SLICED[si]))
                slice = SLICE_FULL;
        n = play(e, &e->presets[j], &SFX_PATCHES[j], one, per, &st, slice);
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
    for (j = 0; j < NELEM(VARIANTS); j++) {             /* les variantes : un autre réglage du SLICER */
        stats_t st = {0, 0, 0, 0, 0};
        uint32_t p;
        for (p = 0; p < e->npresets && strcmp(e->presets[p].name, VARIANTS[j].preset); p++)
            ;
        if (p == e->npresets) {
            printf("variante %s : preset %s introuvable\n", VARIANTS[j].file, VARIANTS[j].preset);
            ok = 0;
            continue;
        }
        preset_t pr = e->presets[p];                    /* des copies : la retouche ne touche pas aux tables */
        sfx_patch_t pa = SFX_PATCHES[p];
        if (VARIANTS[j].tweak)
            VARIANTS[j].tweak(&pr, &pa);
        n = play(e, &pr, &pa, one, per, &st, VARIANTS[j].depth);
        snprintf(path, sizeof path, "%s/sfx_var_%s.wav", dir, VARIANTS[j].file);
        ok &= write_wav(path, one, n) && st.nonzero > 0 && st.vpeak <= VOICE_FS;
        printf("variante %-15s crête d'une voix %5d / %d  %s\n", VARIANTS[j].file, st.vpeak, VOICE_FS,
               !st.nonzero ? "SILENCE !" : st.vpeak > VOICE_FS ? "VOIX TROP FORTE !" : "ok");
    }

    free(one);
    free(all);
    return ok ? 0 : 1;
}
