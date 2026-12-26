/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* TOXIC côté son : ce que l'interface (tox_ui.c) demande au rendu audio de Felucca, sans toucher à ses fichiers au-delà de quelques accroches
 * (« FELUCCA_TOXUI » dans core.h, engines.c, fx.c, seq.c).
 *
 *   - le niveau de chaque preset, mesuré dans la maquette ;
 *   - l'onde de l'algo, recopiée pour le dessin de l'accueil ;
 *   - le LFO sur un réglage que Felucca ne sait pas moduler, ou pas dans le patch (tox_lfo_begin) ;
 *   - le changement de pattern, au début d'un pas (tox_nx_take ; préparé par tox_patt.c).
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

/* ================================================================ le changement de pattern */
#define TOX_NPAT 16u
/* les réglages de la piste qui font le son, avec l'enveloppe, le LFO, les effets, le SLICER, VOLUME, MONO / POLY et SPREAD */
static const uint8_t TOX_NXP[23] = {P_ATK, P_DEC, P_SUS, P_REL, P_LRATE, P_LWAVE, P_DLY, P_REV, P_SLCR, P_SLPAT, P_SLRATE, P_SLDEPTH, P_LEVEL, P_VOICE, P_SPRD,
                                    P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7};
/* ce que DEPTH et DEST du LFO deviennent : les routages de Felucca, et tox.lat / lhi / ldep (calculé par tox_ui.c tox_lfo_calc) */
typedef struct { int16_t pit, amp, shp, pan; uint16_t lat; uint8_t lhi, ldep; } tox_lv_t;
static struct {
    volatile uint8_t next;                              /* le pattern qui attend + 1, écrit en dernier par l'interface ; 0 = aucun */
    volatile uint8_t done, did;                         /* celui que le rendu a pris + 1 ; 1 = avec son son */
    volatile uint8_t snd, bpm_on, now;                  /* SON, TEMPO (1 = CHANGE), DEPART (1 = DIRECT) : gardés ici, lus au dernier moment */
    uint8_t len, swing, gate, bpm;
    int8_t trans;
    int16_t p[NELEM(TOX_NXP)], ins[3];                  /* ins : l'INSERT de CRUSH (IA, IB, TYPE) */
    uint16_t gain;
    tox_lv_t lfo;
    sfx_patch_t pa;
} tox_nx = {.snd = 1};                                  /* TEMPO sur GARDE : la boîte à rythmes ne change pas de tempo */
static step_t tox_nx_st[NSTEP] __attribute__((section(".pool")));
static void seq_release(track_t *t);                    /* seq.c */
static void arp_forget(track_t *t);
static void trk_all_off(track_t *t);                    /* voice.c */

static void tox_lfo_put(const tox_lv_t *o)              /* interruptions coupées, ou dans l'interruption */
{
    int16_t *p = trk[0].p;
    p[P_LD_PIT] = o->pit;
    p[P_LD_AMP] = o->amp;
    p[P_LD_SHP] = o->shp;
    p[P_M1SRC] = MS_LFO;
    p[P_M1DST] = MD_PAN;
    p[P_M1AMT] = o->pan;
    tox.lat = o->lat;
    tox.lhi = o->lhi;
    tox.ldep = o->ldep;
}
static void tox_crush_put(const int16_t *ins)
{
    int16_t *p = trk[0].p;
    p[P_IA] = ins[0];
    p[P_IB] = ins[1];
    p[P_IC] = 127;
    p[P_IMIX] = 127;
    p[P_ITYPE] = ins[2];
}
static __attribute__((noinline)) void tox_nx_sound(void)
{
    uint32_t i;
    for (i = 0; i < NELEM(TOX_NXP); i++)
        trk[0].p[TOX_NXP[i]] = tox_nx.p[i];
    tox_lfo_put(&tox_nx.lfo);
    tox_crush_put(tox_nx.ins);
    tox.gain = tox_nx.gain;
    sfx_patch_write(0, &tox_nx.pa);
}
/* Le pattern préparé remplace la boucle, le son (SON) et le tempo (TEMPO). Une fois par changement, coût fixe : ~700 octets de pas, ~35 réglages.
 * Appelé par seq_tick au début d'un pas, avant ses notes ; ou par l'interface, à l'arrêt, interruptions coupées. */
static __attribute__((noinline)) void tox_nx_take(void)
{
    track_t *t = &trk[0];
    seq_release(t);
    t->rh_n = t->rskip_n = t->rat_left = 0;             /* une note en cours d'enregistrement était pour l'ancienne boucle */
    if (tox_nx.snd) {                                   /* comme un preset chargé : ce qui sonne se relâche. Les touches tenues gardent l'arpège */
        trk_all_off(t);
        arp_forget(t);
        tox_nx_sound();
    }
    memcpy(t->step, tox_nx_st, sizeof t->step);
    t->p[P_SLEN] = tox_nx.len;
    t->p[P_SSWING] = tox_nx.swing;
    t->p[P_SGATE] = tox_nx.gate;
    t->p[P_TRANS] = tox_nx.trans;
    if (tox_nx.bpm_on && !song.g[G_CLOCK])              /* (horloge externe : c'est elle qui donne le tempo) */
        song.g[G_BPM] = tox_nx.bpm;
    tox_nx.did = tox_nx.snd;
    tox_nx.done = tox_nx.next;
    tox_nx.next = 0;
}
/* FIN : quand la boucle revient au pas 1. DIRECT : à ce pas, sans revenir au pas 1, donc toujours calé sur la boîte à rythmes */
static inline int tox_nx_due(const track_t *t) { return tox_nx.next && t == trk && (tox_nx.now || !t->seq_idx); }
