/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les 16 patterns (page PATT). Un pattern garde la boucle (les 64 pas, LEN, SWING, GATE, TRANSPOSE), le son retouché et le tempo. L'arpège,
 * l'octave et le volume général n'y sont pas : ce sont des gestes de jeu.
 *
 * EN FLASH : deux objets de storage.c (OBJ_PATT0, OBJ_PATT1), 8 patterns chacun, à la place des projets 3 et 4 de Felucca. Écrire coupe le son un
 * instant (un secteur s'efface, interruptions coupées) : SAVE range donc en RAM, et tox_pat_poll écrit à l'arrêt, quand plus rien ne sonne. D'ici
 * là, l'écran le dit (AU STOP). storage.c écrit la copie qui n'est pas la bonne, puis son en-tête en dernier : une coupure de courant laisse
 * l'ancienne version. Rien n'est écrit tant qu'on n'enregistre pas de pattern. Tous sont relus à l'allumage : en lancer un ne lit jamais la flash.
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
    uint8_t used, ti, tp, bpm, trans, ldep, ldst, crush;    /* used : 0 = libre, sinon le numéro du format (TOX_PFMT) ; trans : + 12 */
    uint8_t loop[3], p[NELEM(TOX_NXP)];                 /* loop : LEN, SWING, GATE */
    uint8_t rsv[96 - 24 - 8 - 3 - NELEM(TOX_NXP)];
} tox_pat_t;
_Static_assert(sizeof(sfx_patch_t) == 24u && sizeof(tox_pat_t) == 480u, "un pattern : 480 octets, 8 par objet de flash");
#define TOX_PFMT 1u                                     /* à augmenter si tox_pat_t change : une version inconnue est lue comme une case libre */
#define TOX_PPO 8u                                      /* patterns par objet de flash */
#if FELUCCA_FLASH
_Static_assert(TOX_PPO * sizeof(tox_pat_t) <= ST_PAYLOAD_MAX, "8 patterns tiennent dans un secteur");
#endif
static tox_pat_t tox_pats[TOX_NPAT] __attribute__((section(".pool")));
static struct {
    uint32_t t, last;                                   /* depuis quand rien ne sonne ; la dernière écriture ratée */
    uint32_t base;                                      /* la boucle qu'on peut perdre sans question (tox_loop_sig), 0 = aucune */
    uint16_t pend;                                      /* pas encore en flash : un bit par pattern */
    uint8_t err;
} tox_ps;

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
static uint32_t tox_loop_sig(void)                      /* les notes et LEN, en un nombre jamais nul */
{
    uint32_t i, h = 2166136261u;
    uint8_t len = (uint8_t)TT->p[P_SLEN];
    for (i = 0; i < NSTEP; i++) {
        tox_pstep_t o = tox_pack(&TT->step[i]);
        h = as_mix(h, &o, sizeof o);
    }
    return as_mix(h, &len, 1) | 1u;
}
/* des notes seraient perdues ? Un son retouché ne compte pas : en jouant, on tourne les potards sans arrêt. Ni la boucle rendue à l'allumage, ni
 * celle d'un pattern qu'on vient d'effacer, tant qu'on n'y touche pas (tox_ps.base) */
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
    return q->used ? q->loop[0] != (uint8_t)TT->p[P_SLEN] : S.edited && any && tox_loop_sig() != tox_ps.base;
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
    uint32_t i, was = as_mix(2166136261u, q, sizeof *q);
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
    q->used = TOX_PFMT;
    if (as_mix(2166136261u, q, sizeof *q) != was)                  /* (rien n'a changé : la flash ne s'use pas) */
        tox_ps.pend |= (uint16_t)(1u << n);
    tox_ps.t = fm1_ms;
    S.pcur = (uint8_t)n;
    S.edited = 1;
    if (tox_nx.next == n + 1u)                          /* il attendait déjà : dans sa nouvelle version */
        tox_pat_arm(n);
}
/* la case n redevient libre. Si c'est le pattern en cours, sa boucle continue de jouer : SAVE la remettrait */
static void tox_pat_erase(uint32_t n)
{
    if (tox_nx.next == n + 1u)                          /* il attendait son tour */
        tox_nx.next = 0;
    RING_PUBLISH();
    tox_pat_follow();                                   /* (le séquenceur l'a peut-être pris à l'instant : l'interface suit avant l'effacement) */
    if (n == S.pcur && !tox_pat_dirty())
        tox_ps.base = tox_loop_sig();
    memset(&tox_pats[n], 0, sizeof tox_pats[n]);
    tox_ps.pend |= (uint16_t)(1u << n);
    tox_ps.t = fm1_ms;
}
/* où en est le pattern n, et ce que l'écran en dit */
enum { TW_OK, TW_RAM, TW_STOP, TW_SOON, TW_ERR };       /* TW_OK : en flash, ou libre */
static const char *const N_TWAIT[] = {"", "EN RAM", "AU STOP", "ECRITURE", "ERREUR"};
static uint32_t tox_pat_wait(uint32_t n)
{
    if (!((tox_ps.pend >> n) & 1u))
        return TW_OK;
#if FELUCCA_FLASH
    if (flash_ok)
        return transport_busy() ? TW_STOP : tox_ps.err ? TW_ERR : TW_SOON;
#endif
    return TW_RAM;                                      /* puce de flash inconnue : rien ne s'écrit */
}
/* boucle principale, à chaque passage (main.c) : les patterns enregistrés vont en flash, à l'arrêt, 2 s après la dernière note */
static void tox_pat_poll(void)
{
#if FELUCCA_FLASH
    uint32_t o;
    if (!tox_ps.pend || !flash_ok)
        return;
    if (!autosave_quiet()) {
        tox_ps.t = fm1_ms;
        return;
    }
    if (fm1_ms - tox_ps.t < 2000u || (tox_ps.err && fm1_ms - tox_ps.last < AS_RETRY_MS))
        return;
    for (o = 0; !((tox_ps.pend >> (o * TOX_PPO)) & 0xFFu); o++)
        ;                                               /* un objet par passage : l'écran et les touches suivent entre les deux */
    tox_ps.err = st_save(OBJ_PATT0 + o, &tox_pats[o * TOX_PPO], TOX_PPO * sizeof(tox_pat_t)) != 0;
    if (tox_ps.err) {
        tox_ps.last = fm1_ms;
        tox_msg("ERREUR FLASH", 1500);
        return;
    }
    tox_ps.pend &= (uint16_t)~(0xFFu << (o * TOX_PPO));
    if (!tox_ps.pend && S.pop == POP_NONE)
        tox_msg("PATTERNS GARDES", 1000);
#endif
}
/* un pattern relu : jouable tel quel, ou refusé. Le CRC a déjà écarté les octets abîmés ; ceci couvre un format ou un algo d'une autre version */
static uint32_t tox_pat_check(tox_pat_t *q)
{
    uint32_t i;
    if (q->used != TOX_PFMT || q->ti >= TOX_N || q->pa.wave >= SFX_NWAVE || q->pa.alg >= NELEM(ALGS) || !q->loop[0] || q->loop[0] > NSTEP)
        return 0;
    if (q->tp >= tox_count(q->ti))
        q->tp = 0;
    q->bpm = (uint8_t)clamp(q->bpm, 40, 240);
    q->trans = (uint8_t)clamp(q->trans, 0, 24);
    q->ldep = (uint8_t)clamp(q->ldep, 0, 127);
    q->ldst = q->ldst < NELEM(N_TLDEST) ? q->ldst : 0u;
    q->crush = (uint8_t)clamp(q->crush, 0, 127);
    q->loop[1] = (uint8_t)clamp(q->loop[1], TP[P_SSWING].min, TP[P_SSWING].max);
    q->loop[2] = (uint8_t)clamp(q->loop[2], TP[P_SGATE].min, TP[P_SGATE].max);
    for (i = 0; i < NELEM(TOX_NXP); i++) {              /* (P_E0..7 : les réglages du moteur, 0 à 127, sans plage dans TP) */
        uint32_t id = TOX_NXP[i], e = id >= P_E0 && id <= P_E7;
        q->p[i] = (uint8_t)clamp(q->p[i], e ? 0 : TP[id].min, e ? 127 : TP[id].max);
    }
    for (i = 0; i < NSTEP * 4u; i++)
        q->st[i / 4u].note[i % 4u] &= 127u;
    for (i = 0; i < NSTEP; i++)
        if (((q->st[i].bits >> 2) & 7u) > 4u)
            q->st[i].bits = ST_REST;
    return 1;
}
/* l'allumage, après tox_adopt : relit les 16, puis retrouve celui dont l'autosave a rendu la boucle. Il redevient le pattern en cours, avec son
 * son retouché. Aucun : la première case libre, pour que SAVE n'écrase rien sans le vouloir */
static void tox_pat_boot(void)
{
    uint32_t o, i, n = TOX_NPAT, empty = TOX_NPAT;
    memset(tox_pats, 0, sizeof tox_pats);
    memset(&tox_ps, 0, sizeof tox_ps);
#if FELUCCA_FLASH
    for (o = 0; flash_ok && o < TOX_NPAT / TOX_PPO; o++)
        if (st_load(OBJ_PATT0 + o, &tox_pats[o * TOX_PPO], TOX_PPO * sizeof(tox_pat_t)) != (int)(TOX_PPO * sizeof(tox_pat_t)))
            memset(&tox_pats[o * TOX_PPO], 0, TOX_PPO * sizeof(tox_pat_t));
#endif
    for (o = 0; o < TOX_NPAT; o++) {
        const tox_pat_t *q = &tox_pats[o];
        if (!tox_pat_check(&tox_pats[o])) {
            memset(&tox_pats[o], 0, sizeof tox_pats[o]);
            empty = empty < o ? empty : o;
            continue;
        }
        if (n < TOX_NPAT || q->ti != S.ti || q->tp != S.tp || q->loop[0] != tox_len())
            continue;
        for (i = 0; i < NSTEP; i++) {
            tox_pstep_t s = tox_pack(&TT->step[i]);
            if (memcmp(&s, &q->st[i], sizeof s))
                break;
        }
        n = i == NSTEP ? o : n;
    }
    S.pcur = S.psel = (uint8_t)(n < TOX_NPAT ? n : empty < TOX_NPAT ? empty : 0u);
    if (n < TOX_NPAT) {
        tox_pat_arm(n);
        fm1_irq_off();
        tox_nx_take();
        fm1_irq_on();
        tox_pat_follow();
    } else
        tox_ps.base = tox_loop_sig();                   /* l'autosave écrit au plus une fois par minute : c'est souvent une version d'avant SAVE */
}
/* la case où va SAVE : celle choisie sur PATT, celle en cours partout ailleurs (on ne remplace pas une case qu'on ne voit pas) */
static uint32_t tox_pat_target(void) { return S.page == PG_PATT ? S.psel : S.pcur; }
static void tox_pat_msg(const char *a, uint32_t n, const char *b)
{
    char m[24];
    str_cpy(m, a, sizeof m);
    tox_two(m + str_len(m), (int32_t)n + 1);
    str_cpy(m + str_len(m), b, 12);
    tox_msg(m, 1000);
}
/* « SAUVE 01 » ou « EFFACE 01 », et ce qui manque pour que ce soit encore vrai après l'extinction */
static void tox_pat_said(const char *what, uint32_t n)
{
    uint32_t w = tox_pat_wait(n);
    char b[12] = " ";
    str_cpy(b + 1, N_TWAIT[w], sizeof b - 1u);
    tox_pat_msg(what, n, w == TW_OK || w == TW_SOON ? "" : b);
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
