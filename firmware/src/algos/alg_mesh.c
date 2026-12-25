/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * MESH — timbre METAL
 * ============================================================================================
 * Idée       Une vraie petite peau de 8 x 8 points : peaux et gongs impossibles.
 * Calcul     u' = 2 u - u(-1) + L (voisins - 4 u), stable si L <= 1/2 ; L est calculé pour que le premier mode
 *            soit la note. La tension monte avec l'énergie : la hauteur s'envole à la frappe.
 * Année      1993
 * Auteur     Scott Van Duyne et Julius O. Smith (Stanford).
 * Source 1   S. Van Duyne, J. O. Smith, « Physical Modeling with the 2-D Digital Waveguide Mesh », 1993 (PDF) :
 *            https://ccrma.stanford.edu/~jos/pdf/mesh.pdf
 * Potard A   tenue (frottement)
 * Potard B   tension qui monte avec la force du coup
 * Potard C   endroit du coup : centre ou bord
 * Sur FM-1   ~2 160 instructions par échantillon, 808 octets : UNE voix à la fois. Au-dessus de ~2,4 kHz la
 *            hauteur ne monte plus. */

#define ALG_MW 10u
#define ALG_MMAX 4200000            /* borne d'un point ; -4 000 000 ressemblait à une adresse de ROM pour tools/build.py */
typedef struct { int32_t e; uint8_t cur, hit; int32_t u[2][ALG_MW * ALG_MW]; } alg_mesh_t;
static void alg_mesh(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_mesh_t *s = st;
    int32_t l = (int32_t)((in->inc >> 16) * 815u >> 10), l2, dm, nl = alg_lv(in->p[1]);
    uint32_t i, x, y;
    l = l > 2800 ? 2800 : l;                            /* au-dessus de ~2,4 kHz la hauteur ne monte plus */
    l2 = (l * l) >> 8;                                  /* L en Q16 */
    l2 += (int32_t)((((uint32_t)l2 >> 2) * ((uint32_t)((s->e >> 6) * nl) >> 12)) >> 6);     /* tension : jusqu'à x 4,6 */
    l2 = clamp(l2, 8, 31000);
    dm = 4 + ((4096 - alg_lv(in->p[0])) * (4096 - alg_lv(in->p[0])) >> 15);                 /* frottement, Q16 */
    if (!s->hit) {                                      /* le coup : une bosse de 2 x 2 points */
        uint32_t c = 11u * (1u + ((uint32_t)(4096 - alg_lv(in->p[2])) * 3u >> 12));
        s->u[0][c] = s->u[0][c + 1] = s->u[0][c + ALG_MW] = s->u[0][c + ALG_MW + 1] = 700000;
        for (i = 0; i < ALG_MW * ALG_MW; i++)
            s->u[1][i] = s->u[0][i];                    /* vitesse nulle au départ */
        s->hit = 1;
    }
    for (i = 0; i < n; i++) {
        int32_t *u = s->u[s->cur], *p = s->u[s->cur ^ 1u], v;
        for (y = 1; y < ALG_MW - 1u; y++)
            for (x = y * ALG_MW + 1u; x < y * ALG_MW + ALG_MW - 1u; x++) {
                int32_t lap = u[x - 1u] + u[x + 1u] + u[x - ALG_MW] + u[x + ALG_MW] - 4 * u[x], ve = u[x] - p[x];
                p[x] = clamp(u[x] + ve - mulq16(ve, (uint32_t)dm) + mulq16(lap, (uint32_t)l2), -ALG_MMAX, ALG_MMAX);
            }
        s->cur ^= 1u;
        v = (p[6 * ALG_MW + 7] + p[3 * ALG_MW + 6]) >> 4;
        s->e += ((v < 0 ? -v : v) - s->e) >> 7;
        s->e = s->e > 60000 ? 60000 : s->e;
        o[i] = alg_sat(v);
    }
}
