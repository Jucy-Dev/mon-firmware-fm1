/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les briques communes aux algos de TIMBRE (alg_*.c, un fichier par algo) et leur interface.
 *
 * Un algo de timbre est une SOURCE : il remplit un bloc de n échantillons (CTL au plus) à +-32767. Il prend la place de l'onde dans le moteur
 * TOXIC (eng_sfx.c) : le MIX, le FILTRE, le DRIVE, le RING et le ROUGH viennent après, communs à tous.
 *
 * Règles (CLAUDE.md, « TEMPS RÉEL ») : entiers 32 bits, aucune multiplication 64 bits, aucune allocation, coût borné, divisions par bloc
 * seulement (sauf osc_saw de dsp.c, qui divise près de ses sauts). Trois potards A B C en Q8 (0 .. 127 << 8), déjà lissés par le moteur.
 *
 * Ajouter un algo : son fichier, une ligne à la FIN de ALGS[] (algos.c), ses textes et presets (proto/maquette/liste.py). */
#ifndef ALG_H
#define ALG_H
#include <stddef.h>
#include "alg_tables.h"                                /* ALG_EXP, ALG_LOR, ALG_RING : écrites par tools/gen_alg_tables.py */

typedef struct {
    uint32_t inc;              /* incrément de phase de la note (2^32 = un tour) */
    int32_t p[3];              /* A, B, C : 0 .. 127 << 8 */
    int32_t vel;               /* 0 .. 127 */
    int32_t gate;              /* 1 = touche enfoncée */
} alg_in_t;

typedef struct {               /* une ligne du registre ALGS[] */
    const char *name;
    void (*run)(void *st, const alg_in_t *in, int32_t *o, uint32_t n);
    void (*on)(void *st);      /* facultatif : départ de note (l'état est déjà à zéro, sauf la graine) */
    void (*tick)(const int32_t *p);   /* facultatif : une fois par bloc et par piste, avant les voix (état commun) */
    uint16_t size;             /* octets d'état par voix */
    uint8_t seed_at;           /* décalage de la graine du hasard dans l'état (255 = pas de hasard) */
    uint8_t poly;              /* voix au plus, 0 = toutes (NVOICE) : un algo trop cher ferait couper le son */
} alg_t;
#define ALG_SV(t, voix) sizeof(t), (uint8_t)offsetof(t, seed), (voix)
#define ALG_ZV(t, voix) sizeof(t), 255, (voix)
#define ALG_S(t) ALG_SV(t, 0)
#define ALG_Z(t) ALG_ZV(t, 0)
/* où ranger un gros état commun : le firmware le met dans .pool (la RAM est presque pleine) */
#ifndef SFX_POOL
#define SFX_POOL
#endif

/* ================================================================ briques --- */
#define ALG_QUART 0x40000000u                          /* un quart de tour : cos = sinus avancé */
static inline int32_t alg_cos(uint32_t ph) { return sine_i(ph + ALG_QUART); }
static inline int32_t alg_lv(int32_t p) { return (p * 4129) >> 15; }                  /* potard -> Q12 (0 .. 4096) */
static inline int32_t alg_n16(int32_t *s) { return (int32_t)noise32(s) >> 16; }       /* bruit blanc +-32768 */
static inline int32_t alg_u12(int32_t *s) { return (int32_t)(noise32(s) >> 20); }     /* tirage 0 .. 4095 */
static inline int32_t alg_sat(int32_t x) { return clamp(x, -32767, 32767); }
static inline int32_t alg_mix(int32_t a, int32_t b, int32_t q12) { return a + (((b - a) * q12) >> 12); }
/* inc x r / 4096, r < 2^16 (même calcul que sfx_scale_inc) */
static inline uint32_t alg_mul12(uint32_t inc, uint32_t r) { return (inc >> 12) * r + (((inc & 4095u) * r) >> 12); }
/* un rapport de fréquences en Q12 pour un écart en 1/16 de demi-ton (-1535 .. 767 ; une division, par bloc) */
static uint32_t alg_ratio(int32_t s16)
{
    return pitch_inc((uint32_t)clamp(1024 + s16, 0, 2047)) / (pitch_inc(1024) >> 12);
}
/* une fréquence fixe (indépendante de la note) : 1/16 de demi-ton MIDI -> incrément */
static uint32_t alg_hz(int32_t p16) { return pitch_inc((uint32_t)clamp(p16, 0, 2047)); }
/* filtre anti-DC : retire la moyenne glissante (~27 Hz ; J. O. Smith, Intro. to Digital Filters, « DC blocker ») */
static inline int32_t alg_dc(int32_t *st, int32_t x)
{
    *st += (x * 256 - *st) >> 8;
    return alg_sat(x - (*st >> 8));
}
/* exp(-x), x en Q12 (8 << 12 au plus) ; 1 / (1 + x^2), x en Q12 (32 << 12 au plus) */
static inline int32_t alg_exp(int32_t x)
{
    int32_t i = x >> 7;
    return i >= 256 ? 0 : ALG_EXP[i] + (((ALG_EXP[i + 1] - ALG_EXP[i]) * (x & 127)) >> 7);
}
static inline int32_t alg_lor(int32_t x)
{
    int32_t i;
    x = x < 0 ? -x : x;
    i = x >> 8;
    return i >= 512 ? 0 : ALG_LOR[i] + (((ALG_LOR[i + 1] - ALG_LOR[i]) * (x & 255)) >> 8);
}
/* passe-bande de Simper (v1), même calcul que sfx_svf */
static inline int32_t alg_bp(const tsvf_t *c, int32_t in, int32_t *ic)
{
    int32_t v3 = in - ic[1], v1 = (c->a1 * ic[0] + c->a2 * v3) >> 13;
    int32_t v2 = ic[1] + ((c->a2 * ic[0] + c->a3 * v3) >> 13);
    ic[0] = clamp(2 * v1 - ic[0], -150000, 150000);
    ic[1] = clamp(2 * v2 - ic[1], -150000, 150000);
    return v1;
}
/* ce filtre réglé sur une fréquence (incrément, 11 kHz au plus) : g = tan(pi f / fs), k = 1 / Q en Q12. Une division, par bloc */
static void alg_bp_at(tsvf_t *c, uint32_t inc, int32_t k)
{
    int32_t g = sine_i(inc >> 1) * 4096 / alg_cos(inc >> 1), den = 4096 + ((g * (g + k)) >> 12);
    c->a1 = (4096 << 13) / den;
    c->a2 = (c->a1 * g) >> 12;
    c->a3 = (c->a2 * g) >> 12;
}
/* une onde en marches d'escalier, sans saut brutal : la marche est étalée sur ~1 échantillon.
 * f = position dans la marche (2^32 = une marche), r = alg_step_r(vitesse) */
static uint32_t alg_step_r(uint32_t sinc) { return (1u << 27) / ((sinc >> 12) | 1u); }
static inline int32_t alg_step(int32_t prev, int32_t cur, uint32_t f, uint32_t sinc, uint32_t r)
{
    return f >= sinc ? cur : prev + (((cur - prev) >> 1) * (int32_t)(((f >> 12) * r) >> 13) >> 13);
}
static void alg_phase_on(void *st) { *(uint32_t *)st = 0xFFFFFFFFu; }   /* la 1re période commence tout de suite */
#endif
