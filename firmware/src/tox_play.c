/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* TOXIC côté son : ce que l'interface (tox_ui.c) demande au rendu audio de Felucca, sans toucher à ses fichiers au-delà de quelques accroches
 * (« FELUCCA_TOXUI » dans core.h, engines.c, fx.c, seq.c).
 *
 *   - le niveau de chaque preset, mesuré dans la maquette ;
 *   - l'onde de l'algo, recopiée pour le dessin de l'accueil.
 * Seule la piste 1 joue ; les trois autres sont muettes (tox_ui.c tox_tracks).
 *
 * Tout ici tourne dans l'interruption audio : mémoire statique, pas d'attente, pas de division, pas de 64 bits. L'interface écrit tox.gain et
 * tox.tap (des variables simples) ; elle lit le reste pour dessiner. */
#define TOX_SCOPE 2048u

static struct {
    /* écrit par l'interface */
    volatile uint8_t tap;                               /* l'accueil est à l'écran : recopier l'onde */
    volatile uint16_t gain;                             /* niveau du preset, Q8 */
    /* écrit par le rendu */
    const voice_t *tapv;                                /* la voix la plus récente : c'est elle qu'on dessine */
    uint32_t sw, inc;
} tox = {.gain = 256};
static int16_t tox_scope[TOX_SCOPE] __attribute__((section(".pool")));

/* l'onde de l'algo (eng_sfx.c SFX_TAP) */
static __attribute__((noinline)) void tox_tap(const int32_t *b, uint32_t n, uint32_t inc, const voice_t *v)
{
    uint32_t i;
    if (!tox.tap || v != tox.tapv)
        return;
    tox.inc = inc;
    for (i = 0; i < n; i++)
        tox_scope[tox.sw++ % TOX_SCOPE] = (int16_t)clamp(b[i], -32767, 32767);
}
/* la voix à dessiner (seq.c events_block, avant le rendu : les deux cœurs lisent la même valeur) */
static void tox_voice(void)
{
    const track_t *t = &trk[0];
    uint32_t i;
    tox.tapv = 0;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && (!tox.tapv || t->v[i].age > tox.tapv->age))
            tox.tapv = &t->v[i];
}
/* VOLUME (P_LEVEL, 100 = le niveau du preset) et le niveau du preset, Q12 : 0 .. 4 x 1,27 */
static inline int32_t tox_level(const track_t *t, int32_t lvl)
{
    return t == trk ? (t->p[P_LEVEL] * 41 * (int32_t)tox.gain) >> 8 : lvl;
}
