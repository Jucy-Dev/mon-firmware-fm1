/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les 16 patterns (page PATT). Un pattern garde la boucle (les 64 pas, LEN, SWING, GATE, TRANSPOSE), le son retouché et le tempo. L'arpège,
 * l'octave et le volume général n'y sont pas : ce sont des gestes de jeu.
 *
 * EN RAM SEULEMENT : tout est perdu à l'extinction. Le format est déjà serré (480 octets par pattern) pour tenir un jour en flash.
 *
 * Lancer un pattern en jouant : cette page (boucle principale) prépare tout dans tox_nx, puis met tox_nx.next ; le séquenceur (seq.c seq_tick, dans
 * l'interruption audio) le prend au début du bon pas, avant de jouer ce pas (tox_play.c tox_nx_take). L'écran et les potards suivent juste après
 * (tox_pat_follow). Le rendu n'a donc qu'une copie courte à faire, toujours la même : ni attente, ni calcul. */
typedef struct {
    uint8_t note[4];
    uint8_t bits;                                       /* 0..1 time, 2..4 nombre de notes, 5 accent, 6 slide */
    uint8_t vel;
} tox_pstep_t;
typedef struct {
    tox_pstep_t st[NSTEP];
    sfx_patch_t pa;
    uint8_t used, ti, tp, bpm, trans, ldep, ldst, crush;    /* trans : + 12 */
    uint8_t loop[3], p[NELEM(TOX_NXP)];                 /* loop : LEN, SWING, GATE */
    uint8_t rsv[96 - 24 - 8 - 3 - NELEM(TOX_NXP)];
} tox_pat_t;
_Static_assert(sizeof(sfx_patch_t) == 24u && sizeof(tox_pat_t) == 480u, "un pattern : 480 octets, 8 par objet de flash");
static tox_pat_t tox_pats[TOX_NPAT] __attribute__((section(".pool")));

static tox_pstep_t tox_pack(const step_t *s)
{
    tox_pstep_t o;
    uint32_t n = s->time == ST_NOTE ? s->n : 0u, k;
    n = n > 4u ? 4u : n;
    for (k = 0; k < 4u; k++)
        o.note[k] = k < n ? s->note[k] : 0u;            /* (une case inutilisée ne doit pas compter comme un changement) */
    o.bits = (uint8_t)((s->time == ST_NOTE && !n ? ST_REST : s->time) | n << 2 | (n && s->flags & SF_ACCENT ? 32u : 0u) |
                       (n && s->flags & SF_SLIDE ? 64u : 0u));
    o.vel = n ? s->vel : 0u;
    return o;
}
static void tox_unpack(step_t *s, const tox_pstep_t *o)
{
    memset(s, 0, sizeof *s);
    memcpy(s->note, o->note, 4);
    s->time = o->bits & 3u;
    s->n = (o->bits >> 2) & 7u;
    s->flags = (uint8_t)((o->bits & 32u ? SF_ACCENT : 0u) | (o->bits & 64u ? SF_SLIDE : 0u));
    s->vel = o->vel;
}
/* des notes seraient perdues ? Un son retouché ne compte pas : en jouant, on tourne les potards sans arrêt */
static uint32_t tox_pat_dirty(void)
{
    const tox_pat_t *q = &tox_pats[S.pcur];
    uint32_t i, any = 0;
    for (i = 0; i < NSTEP; i++) {
        tox_pstep_t o = tox_pack(&TT->step[i]);
        any |= (uint32_t)tox_note_at(i);
        if (q->used && memcmp(&o, &q->st[i], sizeof o))
            return 1;
    }
    return q->used ? q->loop[0] != (uint8_t)TT->p[P_SLEN] : S.edited && any;
}
/* prépare le pattern n, puis le donne au séquenceur */
static void tox_pat_arm(uint32_t n)
{
    const tox_pat_t *q = &tox_pats[n];
    tox_pr_t r;
    uint32_t i;
    tox_nx.next = 0;
    RING_PUBLISH();
    tox_find(q->ti, q->tp, &r);
    for (i = 0; i < NSTEP; i++)
        tox_unpack(&tox_nx_st[i], &q->st[i]);
    for (i = 0; i < NELEM(TOX_NXP); i++)
        tox_nx.p[i] = q->p[i];
    tox_nx.len = q->loop[0];
    tox_nx.swing = q->loop[1];
    tox_nx.gate = q->loop[2];
    tox_nx.trans = (int8_t)(q->trans - 12);
    tox_nx.bpm = q->bpm;
    tox_nx.pa = q->pa;
    tox_nx.gain = TOX_GAIN[TOX_ALGOS[q->ti].gain + q->tp];
    tox_lfo_calc(q->ldep, q->ldst, r.nat, &tox_nx.lfo);
    tox_crush_calc(q->crush, tox_nx.ins);
    RING_PUBLISH();
    tox_nx.next = (uint8_t)(n + 1u);
}
/* le séquenceur a pris un pattern : l'algo, le preset et les réglages de l'interface suivent. Appelé avant tout geste (tox_input) */
static void tox_pat_follow(void)
{
    uint32_t done = tox_nx.done;
    const tox_pat_t *q;
    if (tox_nx.next && !song.playing && !transport_req)     /* arrêté par l'horloge externe : plus rien n'attend */
        tox_nx.next = 0;
    if (!done)
        return;
    tox_nx.done = 0;
    S.pcur = (uint8_t)(done - 1u);
    S.edited = 1;                                       /* un preset ne remplace plus cette boucle */
    if (!tox_nx.did)
        return;
    q = &tox_pats[S.pcur];
    S.ti = q->ti;
    S.tp = q->tp;
    S.ldep = q->ldep;
    S.ldst = q->ldst;
    S.crush = q->crush;
    tox_pa = q->pa;
    tox_find(S.ti, S.tp, &tox_pr);
    fm1_irq_off();
    TT->preset = (uint8_t)S.tp;
    trk[1].preset = S.ti;
    tox_nx_sound();                                     /* (encore : un potard a pu écrire l'ancien son entre les deux) */
    fm1_irq_on();
}
static void tox_pat_save(uint32_t n)
{
    tox_pat_t *q = &tox_pats[n];
    uint32_t i;
    for (i = 0; i < NSTEP; i++)
        q->st[i] = tox_pack(&TT->step[i]);
    for (i = 0; i < NELEM(TOX_NXP); i++)
        q->p[i] = (uint8_t)clamp(TT->p[TOX_NXP[i]], 0, 127);
    q->loop[0] = (uint8_t)tox_len();
    q->loop[1] = (uint8_t)TT->p[P_SSWING];
    q->loop[2] = (uint8_t)TT->p[P_SGATE];
    q->trans = (uint8_t)(clamp(TT->p[P_TRANS], -12, 12) + 12);
    q->bpm = (uint8_t)clamp(song.g[G_BPM], 40, 240);
    q->pa = tox_pa;
    q->ti = S.ti;
    q->tp = (uint8_t)S.tp;
    q->ldep = (uint8_t)S.ldep;
    q->ldst = (uint8_t)S.ldst;
    q->crush = (uint8_t)S.crush;
    q->used = 1;
    S.pcur = (uint8_t)n;
    S.edited = 1;
    if (tox_nx.next == n + 1u)                          /* il attendait déjà : dans sa nouvelle version */
        tox_pat_arm(n);
}
/* la case où va SAVE : celle choisie sur PATT, celle en cours partout ailleurs (on ne remplace pas une case qu'on ne voit pas) */
static uint32_t tox_pat_target(void) { return S.page == PG_PATT ? S.psel : S.pcur; }
static void tox_pat_msg(const char *a, uint32_t n, const char *b)
{
    char m[24];
    str_cpy(m, a, sizeof m);
    tox_two(m + str_len(m), (int32_t)n + 1);
    str_cpy(m + str_len(m), b, 8);
    tox_msg(m, 1000);
}
/* key : lancé par SEQ + touche, sinon par PLAY sur la page PATT */
static void tox_pat_launch(uint32_t n, uint32_t key)
{
    uint32_t play = song.playing || seq_counting();
    if (tox_nx.next && (n == S.pcur || tox_nx.next == n + 1u)) {
        tox_nx.next = 0;
        tox_msg("ANNULE", 1000);
        return;
    }
    if (n == S.pcur) {                                  /* celui en cours : PLAY le lance ou l'arrête, une touche le lance */
        if (!play || !key)
            transport_req = play ? 2 : 1;
        if (key)
            tox_pat_msg("PATTERN ", n, "");
        return;
    }
    if (!tox_pats[n].used) {
        tox_pat_msg("PATTERN ", n, " VIDE");
        return;
    }
    if (tox_pat_dirty() && !(S.pop == POP_UNSAVED && S.punsv == n)) {
        S.punsv = (uint8_t)n;
        S.pkey = (uint8_t)key;
        tox_pop(POP_UNSAVED, 4000);
        return;
    }
    S.pop = POP_NONE;
    S.psel = (uint8_t)n;
    tox_pat_arm(n);
    if (!play) {                                        /* à l'arrêt : tout de suite */
        fm1_irq_off();
        if (tox_nx.next)
            tox_nx_take();
        fm1_irq_on();
        tox_pat_follow();
        transport_req = 1;
    }
    if (S.page != PG_PATT)
        tox_pat_msg("PATTERN ", n, "");
}
