/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * RESSORT — timbre METAL
 * ============================================================================================
 * Idée       Un ressort qu'on frappe : les aigus arrivent avant les graves, et le clic devient un « piou » de
 *            laser.
 * Calcul     24 passe-tout du 1er ordre en cascade, (a + z^-k) / (1 + a z^-k), dans une boucle à retard : chaque
 *            tour étale un peu plus le clic. La boucle est raccourcie du retard des passe-tout dans le grave.
 * Année      2009
 * Auteur     Vesa Välimäki, Jonathan Abel, Julius O. Smith ; Julian Parker (réverbération à ressort).
 * Source 1   J. Parker, « Efficient Dispersion Generation Structures for Spring Reverb Emulation », 2011 (PDF) :
 *            https://acris.aalto.fi/ws/portalfiles/portal/13004391/art_10.1155_2011_646134.pdf
 * Source 2   V. Välimäki, J. Abel, J. O. Smith, « Spectral Delay Filters », JAES 57, 2009
 * Potard A   dispersion : du clic au long « piou », jusqu'à 4 périodes de la note
 * Potard B   tenue : combien de tours dans le ressort
 * Potard C   étire : k = 1 à 4, le « piou » se replie en plusieurs
 * Sur FM-1   ~490 instructions par échantillon (estimation faite sur le Mac), 1 040 octets par voix : 5 voix au plus. */

#define ALG_RM 24
#define ALG_RN 320u                                    /* 138 Hz au plus grave ; une octave plus haut en dessous */
typedef struct { uint32_t t, w; int32_t lp, dc, s[ALG_RM][4]; int16_t d[ALG_RN]; } alg_ressort_t;
/* DISPERS. et ETIRE -> le coefficient des passe-tout (Q11) et leur pas k ; rend la période de la note, Q8 (l'accueil s'en sert aussi) */
static int32_t alg_ressort_a(const alg_in_t *in, int32_t *coef, int32_t *k)
{
    int32_t a = alg_lv(in->p[0]), len = (int32_t)(0xFFFFFFFFu / ((in->inc >> 8) | 1u));
    *k = 1 + (in->p[2] >> 13);
    a = ((a * a) >> 12) * (len >> 12) >> 6;              /* retard voulu dans le grave : 0 .. 4 périodes, en échantillons */
    *coef = clamp((a - ALG_RM * *k) * 2048 / (a + ALG_RM * *k), 0, 1920);
    return len;
}
static void alg_ressort(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_ressort_t *s = st;
    int32_t a, ki, b = 4096 - alg_lv(in->p[1]), g = 32700 - ((b * b) >> 10), len = alg_ressort_a(in, &a, &ki);
    uint32_t i, k = (uint32_t)ki, at = s->t & 3u;
    while (len > (int32_t)(ALG_RN - 2u) << 8)
        len /= 2;
    len = clamp(len - ALG_RM * (int32_t)k * ((2048 + a) * 256 / (2048 - a)), 512, (int32_t)(ALG_RN - 2u) << 8);
    at = at >= k ? 0 : at;
    for (i = 0; i < n; i++) {
        uint32_t r = s->w + ALG_RN - (uint32_t)(len >> 8), r1;
        int32_t j, x, y;
        r = r >= ALG_RN ? r - ALG_RN : r;
        r1 = r ? r - 1u : ALG_RN - 1u;
        x = s->d[r] + (((s->d[r1] - s->d[r]) * (len & 255)) >> 8);
        s->lp += ((x - s->lp) * 230 + 128) >> 8;            /* un peu d'usure dans l'aigu */
        x = ((s->lp * g + 16384) >> 15) + (s->t < 8u ? 200000 : s->t < 16u ? -200000 : 0);          /* le coup : 2 échantillons en haut, 2 en bas */
        s->t += 4u;
        for (j = 0; j < ALG_RM; j++) {                  /* a est négatif : les graves sortent en dernier */
            int32_t *z = &s->s[j][at];
            y = *z - ((a * x + 1024) >> 11);            /* arrondi : sinon 24 étages accumulent un décalage */
            *z = clamp(x + ((a * y + 1024) >> 11), -500000, 500000);
            x = clamp(y, -500000, 500000);
        }
        at = at + 1u >= k ? 0u : at + 1u;
        x = alg_sat(x);
        s->d[s->w] = (int16_t)x;
        s->w = s->w + 1u >= ALG_RN ? 0u : s->w + 1u;
        o[i] = alg_dc(&s->dc, x);
    }
    s->t = (s->t & ~3u) | at;                           /* bits 0-1 : la place dans les passe-tout */
    if (s->t > 0x7FFFFFFFu)
        s->t &= 0x3FFFFFFFu;
}
