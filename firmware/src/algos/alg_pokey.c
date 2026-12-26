/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * POKEY — timbre NUMERIQUE
 * ============================================================================================
 * Idée       Le bruit métallique des consoles Atari : un faux hasard très court, qui se répète assez vite pour
 *            devenir une note.
 * Calcul     Des registres à décalage de 4, 5 et 9 bits font des suites de 15, 31 et 511 bits, plus un vrai
 *            bruit. On les lit en sautant de N bits à la fois, comme le diviseur de la puce : la même suite donne
 *            une autre grille, donc un autre timbre. Ici la lecture suit la note. DEFILE est maison.
 * Année      1979
 * Auteur     Atari (puce POKEY).
 * Source 1   POKEY : https://en.wikipedia.org/wiki/POKEY
 * Potard A   suite : 4 bits, 5 bits, 5 puis 4, 9 bits, 5 puis 9, bruit
 * Potard B   diviseur N, 1 à 31
 * Potard C   défile : N avance tout seul, le timbre bégaie
 * Sur FM-1   ~40 instructions par échantillon (estimation faite sur le Mac), 28 octets par voix. */

typedef struct { uint32_t ph, t; int32_t seed, dc; uint16_t i4, i5, i9; uint8_t b, was; uint8_t add; } alg_pokey_t;
/* suites de longueur maximale : x^4 + x^3 + 1, x^5 + x^3 + 1, x^9 + x^5 + 1 */
#define ALG_P4 0x2C8Fu
#define ALG_P5 0x1A42BB1Fu
static const uint32_t ALG_P9[16] = {0xE8FBC1FFu, 0x8B72904Cu, 0x8951B3E7u, 0x2323AB63u, 0x72188402u, 0x3B2F61AAu, 0x37E5A851u, 0xCAC9FB49u,
                                    0x2C53180Cu, 0x9AE345FDu, 0xB05DF1E6u, 0xBEB41BB6u, 0xE9EA502Au, 0x5E4B9C0Eu, 0xA1CC2457u, 0x07B859B7u};
/* le saut dans une suite de len bits. Un multiple de sa longueur la figerait, donc la rendrait muette : 1 à la place (par bloc : une division) */
static uint32_t alg_pokey_n(uint32_t d, uint32_t len) { return d % len ? d % len : 1u; }
/* un coup d'horloge : les suites sautent de n4, n5 et d bits, et le bit de sortie change (l'accueil le rejoue au ralenti) */
static inline void alg_pokey_clk(alg_pokey_t *s, uint32_t mode, uint32_t n4, uint32_t n5, uint32_t d)
{
    uint32_t b5, k;
    k = s->i5 + n5;
    s->i5 = (uint16_t)(k >= 31u ? k - 31u : k);
    b5 = (ALG_P5 >> s->i5) & 1u;
    s->was = s->b;
    if (mode == 1u)
        s->b = (uint8_t)b5;
    else if ((mode != 2u && mode != 4u) || b5) {        /* 5 puis X : la suite 5 ouvre la porte */
        if (mode == 0u || mode == 2u) {
            k = s->i4 + n4;
            s->i4 = (uint16_t)(k >= 15u ? k - 15u : k);
            s->b = (uint8_t)((ALG_P4 >> s->i4) & 1u);
        } else if (mode < 5u) {
            k = s->i9 + d;
            s->i9 = (uint16_t)(k >= 511u ? k - 511u : k);
            s->b = (uint8_t)((ALG_P9[s->i9 >> 5] >> (s->i9 & 31u)) & 1u);
        } else
            s->b = (uint8_t)(noise32(&s->seed) >> 31);
    }
}
static void alg_pokey(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_pokey_t *s = st;
    uint32_t i, mode = (uint32_t)in->p[0] * 6u >> 15, d = 1u + ((uint32_t)in->p[1] >> 10), c = (uint32_t)in->p[2] >> 8, ck, r, n4, n5;
    ck = mode == 0u ? 15u : mode == 1u ? 31u : 32u;     /* la suite entière dure une période : la note est juste */
    while (ck > 1u && in->inc > 0x70000000u / ck)       /* trop aigu : une octave plus bas */
        ck /= 2u;
    ck *= in->inc > 0x70000000u ? 0x70000000u : in->inc;
    r = alg_step_r(ck);
    if (c) {                                            /* défile : un diviseur de plus toutes les 400 à 12 ms */
        s->t += n * (2u + c * c / 260u);
        if (s->t > 35000u) {
            s->t = 0;
            s->add = (uint8_t)((s->add + 1u) % 31u);
        }
    } else
        s->add = 0;
    d = 1u + (d - 1u + s->add) % 31u;
    n4 = alg_pokey_n(d, 15);
    n5 = alg_pokey_n(d, 31);
    for (i = 0; i < n; i++) {
        s->ph += ck;
        if (s->ph < ck)
            alg_pokey_clk(s, mode, n4, n5, d);
        o[i] = alg_dc(&s->dc, alg_step(s->was ? 24000 : -24000, s->b ? 24000 : -24000, s->ph, ck, r));
    }
}
