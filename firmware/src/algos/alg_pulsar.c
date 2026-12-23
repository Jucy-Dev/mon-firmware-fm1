/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * PULSAR — timbre CHAOTIQUE
 * ============================================================================================
 * Idée       Des petits trains d'ondes séparés par du silence : un rythme qui, accéléré, devient une note.
 * Calcul     La note règle l'intérieur du train (le formant), A la cadence. Enveloppe exponentielle sur chaque
 *            train, attaque courte sans clic. Des trains sautent au hasard (masquage).
 * Année      2001
 * Auteur     Curtis Roads.
 * Source 1   C. Roads, « Sound Composition with Pulsars », JAES 49, 2001 : https://muse.jhu.edu/article/37574
 * Source 2   C. Roads, Microsound, MIT Press, 2001
 * Potard A   cadence des trains, ~4 Hz à ~1 kHz
 * Potard B   cycles par train, 1 à 16
 * Potard C   part de trains supprimés
 * Sur FM-1   ~43 instructions par échantillon, 20 octets par voix. */

typedef struct { uint32_t tr, ph, ep; int32_t seed; uint8_t on; } alg_pulsar_t;
static void alg_pulsar(void *st, const alg_in_t *in, int32_t *o, uint32_t n)
{
    alg_pulsar_t *s = st;
    uint32_t cyc = 1u + (uint32_t)(in->p[1] >> 8) / 8u, i, ei = in->inc / cyc;
    uint32_t ti = pitch_inc((uint32_t)((in->p[0] >> 8) * 12)) >> 1;                         /* ~4 Hz .. ~1 kHz */
    int32_t miss = alg_lv(in->p[2]);
    for (i = 0; i < n; i++) {
        int32_t y = 0;
        if (s->on) {
            int32_t w = alg_exp((int32_t)(s->ep >> 18) * 2);                                /* e^-x, x 0 .. 8 */
            if (s->ep < 0x04000000u)
                w = (w * (int32_t)(s->ep >> 14)) >> 12;                                     /* attaque sans clic */
            y = (sine_i(s->ph) * w) >> 15;
            s->ph += in->inc;
            s->ep += ei;
            if (s->ep < ei)
                s->on = 0;
        }
        o[i] = y;
        s->tr += ti;
        if (s->tr < ti && alg_u12(&s->seed) >= miss - (miss >> 3)) {
            s->on = 1;
            s->ph = s->ep = 0;
        }
    }
}
