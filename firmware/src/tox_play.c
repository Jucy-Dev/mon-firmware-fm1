/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* TOXIC côté son : ce que l'interface (tox_ui.c) demande au rendu audio de Felucca, sans toucher à ses fichiers au-delà de quelques accroches
 * (« FELUCCA_TOXUI » dans core.h, engines.c, fx.c, seq.c).
 *
 *   - le niveau de chaque preset, mesuré dans la maquette ;
 *   - l'onde de l'algo, recopiée pour le dessin de l'accueil ;
 *   - le LFO sur un réglage que Felucca ne sait pas moduler, ou pas dans le patch (tox_lfo_begin).
 * Seule la piste 1 joue ; les trois autres sont muettes (tox_ui.c tox_tracks).
 *
 * Tout ici tourne dans l'interruption audio : mémoire statique, pas d'attente, pas de division, pas de 64 bits. L'interface écrit tox.gain et
 * tox.tap (des variables simples) ; elle lit le reste pour dessiner. */
#define TOX_SCOPE 2048u
#define TOX_LNONE 0xFFFFu

static struct {
    /* écrit par l'interface */
    volatile uint8_t tap;                               /* l'accueil est à l'écran : recopier l'onde */
    volatile uint16_t gain;                             /* niveau du preset, Q8 */
    /* écrit par l'interface, interruptions coupées : ce que le LFO fait bouger */
    uint16_t lat;                                       /* un P_*, ou 0x100 + un octet du patch ; TOX_LNONE = rien */
    uint8_t lhi, ldep;                                  /* le haut de sa plage (0 .. lhi), DEPTH */
    /* écrit par le rendu */
    const voice_t *tapv;                                /* la voix la plus récente : c'est elle qu'on dessine */
    uint32_t sw, inc;
} tox = {.gain = 256, .lat = TOX_LNONE};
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

/* Le LFO sur un réglage (page LFO, DEST) : la même méthode que la matrice de Felucca (mod.c). La valeur est changée juste avant le rendu du bloc et
 * rendue juste après, dans la même interruption : l'interface et l'autosave ne voient jamais la valeur bougée.
 *   valeur = potard + LFO x DEPTH, +-3/4 de la course à fond (comme FILT), bornée à la plage du réglage.
 * Les sauts de SQR, SAW et S&H sont adoucis (un pôle, ~3 ms) : sans cela, les envois d'effet et RING claqueraient. Formule maison.
 * Coût : quelques instructions par bloc, aucune par échantillon. Appelé par fx.c mix_part, pour la piste 1 seulement. */
static struct { int32_t y; int16_t keep; uint8_t on; } tox_lf;
static __attribute__((noinline)) void tox_lfo_begin(track_t *t)
{
    uint32_t at = tox.lat;
    int32_t v, hi = tox.lhi;
    if (t != trk)
        return;
    tox_lf.on = 0;
    if (at == TOX_LNONE || !tox.ldep || t->engine != ENGI_TOXIC) {
        tox_lf.y = 0;
        return;
    }
    tox_lf.y += (mulq15(t->lfo_val, t->lfo_fade) - tox_lf.y) / 4;
    v = (tox_lf.y * tox.ldep / 32768) * (hi + 1) * 3 / 512;   /* +-127 -> +-3/4 de (hi + 1) */
    if (at < 0x100u) {
        tox_lf.keep = t->p[at];
        t->p[at] = (int16_t)clamp(tox_lf.keep + v, 0, hi);
    } else {
        uint8_t *b = (uint8_t *)&sfx_sync(t)->pa + (at - 0x100u);   /* la copie du rendu, à jour : celle de l'interface ne bouge pas */
        tox_lf.keep = *b;
        *b = (uint8_t)clamp(tox_lf.keep + v, 0, hi);
    }
    tox_lf.on = 1;
}
static __attribute__((noinline)) void tox_lfo_end(track_t *t)
{
    uint32_t at = tox.lat;
    if (t != trk || !tox_lf.on)
        return;
    if (at < 0x100u)
        t->p[at] = tox_lf.keep;
    else
        ((uint8_t *)&sfx_sync(t)->pa)[at - 0x100u] = (uint8_t)tox_lf.keep;
    tox_lf.on = 0;
}
