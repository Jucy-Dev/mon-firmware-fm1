/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* TOXIC côté son : ce que l'interface (tox_ui.c) demande au rendu audio de Felucca, sans toucher à ses fichiers au-delà de quelques accroches
 * (« FELUCCA_TOXUI » dans core.h, engines.c, voice.c, fx.c, seq.c).
 *
 *   - les pistes : la piste 1 joue l'algo ; la 2 est la caisse des compositions, la 4 leur kick ; la 3 est muette ;
 *   - une composition prend la place de la boucle de la piste 1, sur la même horloge (interne ou MIDI) ;
 *   - la place de chaque voix entre la gauche et la droite (NUEE place chaque note) ;
 *   - le niveau de chaque preset, mesuré dans la maquette ;
 *   - l'onde de l'algo, recopiée pour le dessin de l'accueil.
 *
 * Tout ici tourne dans l'interruption audio, sauf ce que dit le contraire : mémoire statique, pas d'attente, pas de division par échantillon, pas
 * de 64 bits. L'interface écrit tox.cmp, tox.gain, tox.tap et cmp_p[] (des variables simples) ; elle lit le reste pour dessiner. */
#include "algos/compos.c"

#define TOX_TRK_SNARE 1u
#define TOX_TRK_STORE 2u                                /* muette : retient la composition et ses potards pour l'autosave (tox_ui.c) */
#define TOX_TRK_KICK 3u
#define TOX_SCOPE 2048u
#define TOX_NEV 64u

static struct {
    /* écrit par l'interface */
    volatile uint8_t cmp;                               /* composition demandée, 1.. dans CMPS[], 0 = la boucle */
    volatile uint8_t tap;                               /* l'accueil est à l'écran : recopier l'onde */
    volatile uint16_t gain;                             /* niveau du preset, Q8 */
    /* écrit par le rendu */
    uint8_t run;                                        /* la composition qui joue */
    uint8_t fresh, was, blk;
    uint8_t pan[2][NVOICE];                             /* pistes 1 et 2 : 0 gauche .. 255 droite, par voix */
    const voice_t *tapv;                                /* la voix la plus récente : c'est elle qu'on dessine */
    uint32_t sw, inc, nev;
    uint32_t slen;                                      /* longueur du pas en cours, en échantillons */
    struct { uint8_t trk, note; uint16_t left; } off[16];   /* notes d'une composition à relâcher, en blocs (0 = libre) */
} tox = {.gain = 256};
static int16_t tox_scope[TOX_SCOPE] __attribute__((section(".pool")));
static struct { int32_t step; int16_t note, pan; } tox_ev[TOX_NEV] __attribute__((section(".pool")));

/* ================================================================ l'onde de l'algo (eng_sfx.c SFX_TAP) */
static __attribute__((noinline)) void tox_tap(const int32_t *b, uint32_t n, uint32_t inc, const voice_t *v)
{
    uint32_t i;
    if (!tox.tap || v != tox.tapv)
        return;
    tox.inc = inc;
    for (i = 0; i < n; i++)
        tox_scope[tox.sw++ % TOX_SCOPE] = (int16_t)clamp(b[i], -32767, 32767);
}

/* ================================================================ gauche et droite */
/* les pistes 1 et 2 pendant une composition : chaque voix a sa place. (tox.run ne change que dans events_block, avant le rendu : les deux
 * cœurs lisent la même valeur) */
static inline int tox_panned(const track_t *t) { return tox.run && t < trk + 2; }
/* une note qui n'est pas d'une composition : le SPREAD de la piste, une voix sur deux de chaque côté (voice.c voice_start) */
static void tox_pan_new(const track_t *t, const voice_t *v)
{
    if (t < trk + 2)
        tox.pan[t - trk][v - t->v] = (uint8_t)(128 + (v->side ? 1 : -1) * t->p[P_SPRD]);
}
/* une voix placée : sa part de gauche dans sb, le reste dans out (track_render additionne ensuite les deux : out = la somme) */
static __attribute__((noinline)) void tox_render(const engine_t *e, track_t *t, voice_t *v, int32_t *out, int32_t *sb, uint32_t n,
                                                 const vmod_t *m)
{
    int32_t x[CTL], l = 256 - tox.pan[t - trk][v - t->v], a;
    uint32_t i;
    for (i = 0; i < n; i++)
        x[i] = 0;
    e->render(t, v, x, n, m);
    for (i = 0; i < n; i++) {                           /* |x| <= VOICE_FS : x * 256 tient en 32 bits */
        a = (x[i] * l) >> 8;
        sb[i] += a;
        out[i] += x[i] - a;
    }
}
/* VOLUME (P_LEVEL, 100 = le niveau du preset) et le niveau du preset, Q12 : 0 .. 4 x 1,27 */
static inline int32_t tox_level(const track_t *t, int32_t lvl)
{
    return t == trk ? (t->p[P_LEVEL] * 41 * (int32_t)tox.gain) >> 8 : lvl;
}

/* une composition joue des doubles croches : un son à l'attaque lente n'aurait pas le temps de naître. MARCHE, lente, y échappe */
static inline int tox_short(const track_t *t) { return t == trk && tox.run && tox.run != 3u; }

/* ================================================================ les notes d'une composition */
static void trk_note_on(track_t *t, uint32_t note, uint32_t vel);   /* voice.c */
static void trk_note_off(track_t *t, uint32_t note);
static uint32_t trk_vmode(const track_t *t);
static void tox_off_all(void)
{
    uint32_t i;
    for (i = 0; i < NELEM(tox.off); i++)
        if (tox.off[i].left) {
            tox.off[i].left = 0;
            trk_note_off(&trk[tox.off[i].trk], tox.off[i].note);
        }
}
static __attribute__((noinline)) void tox_note(uint32_t tr, int32_t note, int32_t vel, int32_t blocks, int32_t pan)
{
    track_t *t = &trk[tr];
    uint32_t i, k = 0;
    note = clamp(note, 0, 127);
    if (tr == 0 && trk_vmode(t) != V_POLY)              /* MONO : la note d'avant se tait */
        tox_off_all();
    for (i = 0; i < NELEM(tox.off); i++) {              /* la même note est relancée, sinon une place libre, sinon la plus proche de sa fin */
        if (tox.off[i].left && tox.off[i].trk == tr && tox.off[i].note == note) {
            k = i;
            break;
        }
        if (tox.off[i].left < tox.off[k].left)
            k = i;
    }
    if (tox.off[k].left && (tox.off[k].trk != tr || tox.off[k].note != note))
        trk_note_off(&trk[tox.off[k].trk], tox.off[k].note);
    tox.off[k].trk = (uint8_t)tr;
    tox.off[k].note = (uint8_t)note;
    tox.off[k].left = (uint16_t)clamp(blocks, 1, 60000);
    trk_note_on(t, (uint32_t)note, (uint32_t)clamp(vel, 1, 127));
    if (tr < 2u && t->v[t->m_vi % NVOICE].note == note)
        tox.pan[tr][t->m_vi % NVOICE] = (uint8_t)clamp(pan, 0, 255);
}
static void cmp_play(int32_t note, int32_t vel, int32_t len, int32_t pan)
{
    int32_t b = len * (int32_t)(tox.slen / CTL);
    uint32_t k = tox.nev++ % TOX_NEV;
    tox_ev[k].step = cmp_step;
    tox_ev[k].note = (int16_t)note;
    tox_ev[k].pan = (int16_t)pan;
    tox_note(0, note + trk[0].p[P_TRANS], vel, b > 24 ? b - 20 : b * 5 / 6, pan);
}
static void cmp_drum(int32_t what, int32_t vel, int32_t pan)
{
    if (what == CMP_KICK)
        tox_note(TOX_TRK_KICK, 36, vel, 100, 128);
    else
        tox_note(TOX_TRK_SNARE, 50, vel, 300, pan);
}

/* ================================================================ l'horloge (seq.c events_block, à la place de seq_tick de la piste 1) */
static uint32_t div_samples(uint32_t div);
static uint32_t step_samples(const track_t *t, uint32_t period, uint32_t idx);
static void seq_release(track_t *t);
static uint32_t tox_ext(uint32_t n);                    /* seq.c : l'avance d'une horloge MIDI sur la grille des pas */
static __attribute__((noinline)) int tox_seq(uint32_t n)                          /* 1 : une composition a la piste 1, la boucle se tait */
{
    track_t *t = &trk[0];
    uint32_t i, period, len;
    tox.tapv = 0;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && (!tox.tapv || t->v[i].age > tox.tapv->age))
            tox.tapv = &t->v[i];
    for (i = 0; i < NELEM(tox.off); i++)
        if (tox.off[i].left && !--tox.off[i].left)
            trk_note_off(&trk[tox.off[i].trk], tox.off[i].note);
    if (tox.run != tox.cmp) {
        tox_off_all();
        seq_release(t);
        tox.run = tox.cmp <= NELEM(CMPS) ? tox.cmp : 0u;
        tox.fresh = 1;
    }
    if (!tox.run)
        return 0;
    n = tox_ext(n);
    if (!song.playing) {
        if (tox.was)
            tox_off_all();
        tox.was = 0;
        return 1;
    }
    tox.was = 1;
    period = div_samples((uint32_t)t->p[P_SDIV]);
    len = t->p[P_SLEN] > 0 ? (uint32_t)t->p[P_SLEN] : 1u;
    t->seq_pos += n;
    for (;;) {                                          /* comme seq_tick : seq_pos à 0x7FFFFFFF = PLAY vient d'être pressé */
        uint32_t cur = step_samples(t, period, t->seq_idx), top = t->seq_pos >= 0x7FFFFFFFu;
        if (t->seq_pos < cur)
            break;
        t->seq_pos = top ? 0u : t->seq_pos - cur;
        t->seq_idx = (uint16_t)((t->seq_idx + 1u) % len);   /* la boucle continue en silence : on la retrouve à sa place */
        if (top || tox.fresh) {                         /* lancée en route : à la double croche suivante, calée sur la mesure */
            for (i = 0; i < TOX_NEV; i++)
                tox_ev[i].step = -9999;
            cmp_seed = 0x5EED1 + tox.run;
            cmp_step = t->seq_idx & 15;
            if (CMPS[tox.run - 1u].on)
                CMPS[tox.run - 1u].on();
            tox.fresh = 0;
        }
        tox.slen = step_samples(t, period, t->seq_idx);
        CMPS[tox.run - 1u].step();
        cmp_step++;
    }
    if (CMPS[tox.run - 1u].tick && !(tox.blk++ & 7u))
        CMPS[tox.run - 1u].tick();
    return 1;
}
