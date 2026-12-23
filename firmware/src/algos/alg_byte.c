/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * BYTEBEAT — timbre NUMERIQUE
 * ============================================================================================
 * Idée       Une formule entière sur un compteur t ; l'octet du bas est le son. Chaque formule est déjà un petit
 *            morceau.
 * Calcul     t avance avec la note jouée (do 4 = 8 kHz, la vitesse d'origine). 8 formules avec deux décalages
 *            réglables.
 * Année      2011
 * Auteur     Ville-Matias Heikkilä, dit viznut.
 * Source 1   V.-M. Heikkilä, « Discovering novel computer music techniques by exploring the space of short
 *            computer programs » : https://arxiv.org/abs/1112.1368
 * Potard A   formule, 1 à 8
 * Potard B   premier décalage, 3 à 12
 * Potard C   second décalage, 3 à 12
 * Sur FM-1   ~39 instructions par échantillon, 12 octets par voix. Le modulo (formule 7) est une division par
 *            échantillon : à mesurer sur la cible. */

typedef struct { uint32_t t, fr; int32_t dc; } alg_byte_t;
static inline uint32_t alg_byte_f(uint32_t f, uint32_t t, uint32_t b, uint32_t c)
{
    switch (f) {
    case 0: return t & (t >> b);                        /* triangle de Sierpinski */
    case 1: return t * (((t >> (b + 4u)) | (t >> (c + 4u))) & 63u & (t >> 4));
    case 2: return (t * 5u & (t >> b)) | (t * 3u & (t >> (c + 3u)));
    case 3: return t * ((t >> b) ^ (t >> c));
    case 4: return ((t >> b) | t | (t >> c)) * 10u + 4u * ((t & (t >> 13)) | (t >> 6));
    case 5: return (t ^ (t >> b)) * ((t >> (c + 2u)) & 15u);
    case 6: return (t % (1u + (t >> (b + 5u)) % 61u)) * (c + 2u) * 3u;
    default: return (t * (t >> b)) ^ (t * (t >> (c + 1u)));
    }
}
static void alg_byte(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_byte_t *s = st;
    uint32_t f = (uint32_t)in->p[0] >> 12, b = 3u + ((uint32_t)in->p[1] >> 8) / 13u, c = 3u + ((uint32_t)in->p[2] >> 8) / 13u, i;
    uint32_t sp = (in->inc >> 16) * 31u;                /* Q16 : 0,18 pas par échantillon au do 4 */
    for (i = 0; i < n; i++) {
        s->fr += sp;
        s->t += s->fr >> 16;
        s->fr &= 0xFFFFu;
        o[i] = alg_dc(&s->dc, ((int32_t)(alg_byte_f(f, s->t, b, c) & 255u) - 128) * 200);
    }
}
