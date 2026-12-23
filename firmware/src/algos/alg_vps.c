/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * VPS — timbre BRILLANT
 * ============================================================================================
 * Idée       On tord la lecture d'un cosinus. Les timbres Casio CZ avec un axe de plus : un balayage résonant
 *            sans filtre.
 * Calcul     La phase est pliée au point (d, v) (éq. 5-6). d = 0,5 et v grand : formant à (2 v - 1) f0 (éq. 8). C
 *            fond deux v voisins (éq. 9-10) pour enlever les coupures.
 * Année      2011, d'après Casio en 1984
 * Auteur     Jari Kleimola, Victor Lazzarini, Joseph Timoney, Vesa Välimäki.
 * Source 1   J. Kleimola et al., « Vector Phaseshaping Synthesis », DAFx-11 (PDF) :
 *            https://mural.maynoothuniversity.ie/4096/1/vps_dafx11.pdf
 * Source 2   Phase distortion synthesis : https://en.wikipedia.org/wiki/Phase_distortion_synthesis
 * Potard A   pli d, position horizontale, 0,03 à 0,97
 * Potard B   hauteur v du pli, 0,25 à 6,25
 * Potard C   net : 0 = coupures franches, 127 = fondu
 * Sur FM-1   ~83 instructions par échantillon, 8 octets par voix. Tout est modulo 2^32 : les débordements de
 *            phase sont voulus. */

typedef struct { uint32_t ph; int32_t dc; } alg_vps_t;
typedef struct { uint32_t d, v, s1, s2; } alg_vpsc_t;
static alg_vpsc_t alg_vps_c(int32_t d12, int32_t v12)   /* pentes en Q12 ; tout est modulo 2^32 */
{
    alg_vpsc_t c;
    c.d = (uint32_t)d12 << 20;
    c.v = (uint32_t)v12 << 20;
    c.s1 = (uint32_t)(v12 * 4096 / d12);
    c.s2 = (uint32_t)((4096 - v12) * 4096 / (4096 - d12));
    return c;
}
static inline int32_t alg_vps_y(const alg_vpsc_t *c, uint32_t x)
{
    uint32_t p = x < c->d ? (x >> 12) * c->s1 : c->v + ((x - c->d) >> 12) * c->s2;
    return -alg_cos(p);
}
static void alg_vps(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_vps_t *s = st;
    int32_t d = 120 + ((alg_lv(in->p[0]) * 3856) >> 12), v = 1024 + alg_lv(in->p[1]) * 6, c = alg_lv(in->p[2]);
    int32_t v0 = v & ~2047, fr = (v & 2047) * 2;
    alg_vpsc_t raw = alg_vps_c(d, v), a = alg_vps_c(d, v0), b = alg_vps_c(d, v0 + 2048);
    uint32_t i;
    for (i = 0; i < n; i++, s->ph += in->inc) {
        int32_t y = 0;
        if (c < 4096)
            y = alg_vps_y(&raw, s->ph);
        if (c)
            y = alg_mix(y, alg_mix(alg_vps_y(&a, s->ph), alg_vps_y(&b, s->ph), fr), c);
        o[i] = alg_dc(&s->dc, (y * 7) >> 3);
    }
}
