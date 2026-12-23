/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * VOSIM — timbre VOIX
 * ============================================================================================
 * Idée       Des petites bosses puis du silence : une voix de robot, nasale.
 * Calcul     À chaque période, N impulsions en sinus carré, de plus en plus faibles. La durée d'une impulsion
 *            fait le formant, fixe quand la note change.
 * Année      1978
 * Auteur     Werner Kaegi et Stan Tempelaars (Utrecht).
 * Source 1   W. Kaegi, S. Tempelaars, « VOSIM, A New Sound Synthesis System », JAES 26, 1978 :
 *            https://aes2.org/publications/elibrary-page/?id=3271
 * Source 2   Csound, opcode vosim : https://csound.com/manual/opcodes/vosim/
 * Potard A   formant, ~200 Hz à ~5 kHz
 * Potard B   nombre de bosses, 1 à 16
 * Potard C   chute d'une bosse à l'autre
 * Sur FM-1   ~43 instructions par échantillon, 20 octets par voix : la voix la moins chère. */

typedef struct { uint32_t ph, fp; int32_t amp, left, dc; } alg_vosim_t;
static void alg_vosim(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_vosim_t *s = st;
    uint32_t i, fi = alg_hz(55 * 16 + (in->p[0] >> 8) * 7);                                 /* ~200 Hz .. ~5 kHz */
    int32_t np = 1 + (in->p[1] >> 8) / 8, dec = 4096 - ((alg_lv(in->p[2]) * 3) >> 2);
    for (i = 0; i < n; i++) {
        int32_t y = 0;
        if (s->left > 0) {
            y = (s->amp * ((32767 - alg_cos(s->fp)) >> 1)) >> 15;                           /* sin^2 = (1 - cos 2x) / 2 */
            s->fp += fi;
            if (s->fp < fi) {
                s->left--;
                s->amp = (s->amp * dec) >> 12;
            }
        }
        o[i] = alg_dc(&s->dc, y);
        s->ph += in->inc;
        if (s->ph < in->inc) {
            s->left = np;
            s->amp = 32767;
            s->fp = 0;
        }
    }
}
