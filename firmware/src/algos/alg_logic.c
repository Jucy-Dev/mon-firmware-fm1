/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * LOGIC — timbre NUMERIQUE
 * ============================================================================================
 * Idée       Deux sinus vus comme des nombres de 16 bits, combinés bit à bit. Du métal sale de console de jeu.
 * Calcul     XOR, AND, OR, puis une somme repliée XOR le mot décalé ; fondu entre deux opérations voisines ; un
 *            filtre anti-DC retire la composante continue.
 * Année      années 1980
 * Auteur     pas d'auteur unique ; assemblage maison.
 * Source 1   V.-M. Heikkilä, musique et opérations bit à bit, 2011 : https://arxiv.org/abs/1112.1368
 * Source 2   J. O. Smith, Introduction to Digital Filters : https://ccrma.stanford.edu/~jos/filters/
 * Potard A   rapport des deux notes, 0,5 à 8 (en demi-tons)
 * Potard B   opération : XOR, AND, OR, somme repliée, en fondu
 * Potard C   nombre de bits du 2e mot qui participent, 1 à 16
 * Sur FM-1   ~60 instructions par échantillon, 12 octets par voix. Repliement fort dans l'aigu : c'est le
 *            caractère du son. */

typedef struct { uint32_t p1, p2; int32_t dc; } alg_logic_t;
static inline int32_t alg_logic_op(uint32_t op, uint32_t a, uint32_t b)
{
    switch (op) {
    case 0: return (int32_t)(a ^ b);
    case 1: return (int32_t)(a & b);
    case 2: return (int32_t)(a | b);
    default: return (int32_t)((a + b) ^ (a >> 1));      /* somme repliée contre le mot décalé : le plus sale */
    }
}
static void alg_logic(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_logic_t *s = st;
    uint32_t i, i2 = alg_mul12(in->inc, alg_ratio((in->p[0] >> 8) * 6 - 192));   /* -1 .. +3 octaves */
    int32_t bp = in->p[1] * 3 / 127, f = (bp & 255) * 16;
    uint32_t op = (uint32_t)bp >> 8, keep = 0xFFFFu << (16 - (in->p[2] >> 11) - 1);
    for (i = 0; i < n; i++) {
        uint32_t a = (uint32_t)(sine_i(s->p1) + 32768) & 0xFFFFu, b = (uint32_t)(sine_i(s->p2) + 32768) & 0xFFFFu & keep;
        int32_t y = alg_logic_op(op, a, b) & 0xFFFF;
        if (f)
            y = alg_mix(y, alg_logic_op(op + 1u, a, b) & 0xFFFF, f);
        o[i] = alg_dc(&s->dc, y - 32768);
        s->p1 += in->inc;
        s->p2 += i2;
    }
}
