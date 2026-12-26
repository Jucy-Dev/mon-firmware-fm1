/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* La machine simulée de la maquette jouable : le VRAI moteur (firmware/src/eng_sfx.c et firmware/src/algos/) dans un petit hôte qui imite, en
 * simplifié, ce que Felucca fait autour : voix, enveloppe, LFO, séquenceur, arpégiateur, SLICER, effets. Compilé pour le Mac (essai.c) et en
 * WebAssembly (web.c). Rien d'ici n'ira dans le firmware : là-bas, seq.c, slicer.c et fx.c de Felucca font ce travail.
 *
 * L'interface ne connaît qu'une chose : une liste de réglages numérotés (M_*), lus par m_get et écrits par m_set. */
#define NVOICE 8
#define NPART 4
#include "fe_tables.h"
#include "../../firmware/engines/src/felucca_engine.h"
enum { P_ATK, P_REL, P_FTYPE, P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_E7, P_COUNT };
typedef struct track {
    int16_t p[P_COUNT];
    voice_t v[NVOICE];
} track_t;
static track_t trk[NPART];
#include "../../firmware/engines/src/dsp.c"
#define ENG_MEM_PART 12888u
static union { uint32_t align; uint8_t b[ENG_MEM_PART]; } eng_mem[NPART];
#define ENG_MEM(p) ((void *)eng_mem[p].b)
#define ENG_MEM_FITS(name, size) _Static_assert((size) <= ENG_MEM_PART, name " state over ENG_MEM_PART")

/* l'onde créée par l'algo : les 2048 derniers échantillons de la note la plus récente, pour l'accueil */
static int16_t m_scope[2048];
static int32_t m_scope_w;
static uint32_t m_scope_age, m_scope_inc;
static void m_tap(const int32_t *b, uint32_t n, uint32_t inc, uint32_t age)
{
    uint32_t i;
    if (age < m_scope_age)
        return;
    m_scope_age = age;
    m_scope_inc = inc;
    for (i = 0; i < n; i++)
        m_scope[m_scope_w++ & 2047] = (int16_t)clamp(b[i], -32767, 32767);
}
#define SFX_TAP(b, n, inc, v) m_tap(b, n, inc, (v)->age)
#include "../../firmware/src/eng_sfx.c"
#include "../../firmware/src/algos/compos.c"

/* ================================================================ les presets (liste.py -> presets.h) --- */
typedef struct {
    int8_t alg;                /* ALGS[], ou -1 : ACID, FM, BITMASK, NOISE */
    uint8_t nat;               /* ondes d'origine : ce que règlent A B C (1 ACID, 2 FM, 3 NOISE, 4 BITMASK) */
    int8_t wave;               /* ondes d'origine, preset commun : l'onde mise à la place, ou -1 */
    int16_t pidx;              /* le preset TOXIC (filtre, drive, MOD, enveloppe), ou -1 : l'algo nu, filtre OFF */
    uint8_t p[3];
    int8_t env;                /* M_ENVS, ou -1 : l'enveloppe du preset TOXIC */
    int8_t sw;                 /* potard qui va et vient, ou -1 */
    uint8_t to;
    int8_t tr;                 /* PITCH, demi-tons */
    uint8_t loop, rev;
    uint16_t gain;             /* Q8 */
} preset2_t;
#include "presets.h"
static const uint8_t M_ENVS[5][4] = {{0, 42, 60, 22}, {8, 60, 127, 45}, {60, 60, 127, 90}, {3, 70, 110, 45}, {0, 74, 40, 60}};

/* ================================================================ les réglages --- */
enum {
    M_A, M_B, M_C, M_PITCH, M_FINE, M_SCOOP,                                    /* ALGO */
    M_MTYPE, M_MAMT, M_MSPEED, M_MSHAPE, M_MDELAY,                              /* MOD */
    M_OSC, M_NOISE, M_RING, M_ROUGH,                                            /* MIX */
    M_CUT, M_RESO, M_FENV, M_FDEC, M_FTYPE, M_ACC, M_VAR,                       /* FILT */
    M_ATK, M_DEC, M_SUS, M_REL,                                                 /* ENV */
    M_LRATE, M_LDEPTH, M_LDEST, M_LWAVE,                                        /* LFO */
    M_DRIVE, M_CRUSH, M_DELAY, M_REVERB,                                        /* FX */
    M_SLMODE, M_SLPAT, M_SLRATE, M_SLDEPTH,                                     /* SLICE */
    M_VOLUME, M_VMODE, M_SPREAD, M_TAG,                                         /* PRST */
    M_BPM, M_LEN, M_SWING, M_GATE,                                              /* SEQ */
    M_AMODE, M_ARATE, M_AOCT, M_AGATE,                                          /* ARP */
    M_COMPO, M_CA, M_CB, M_CC,                                                  /* COMPO : 0 = OFF, 1.. = CMPS[] */
    M_STEP, M_SNOTE, M_SLONG, M_SFLAG,                                          /* STEP */
    M_MASTER, M_REC, M_PLAY, M_OCT, M_TRANS, M_KICK, M_NPARAM
};
static const struct { int16_t lo, hi, def; } M_DESC[M_NPARAM] = {
    {0, 127, 64}, {0, 127, 64}, {0, 127, 0}, {-24, 24, 0}, {0, 127, 64}, {0, 127, 0},
    {0, SFX_NMOD - 1, 0}, {0, 127, 0}, {0, 127, 64}, {0, 127, 64}, {0, 127, 0},
    {0, 127, 127}, {0, 127, 0}, {0, 127, 0}, {0, 127, 0},
    {0, 127, 127}, {0, 127, 0}, {0, 127, 0}, {0, 127, 64}, {0, SFX_NFILT - 1, SFX_OFF}, {0, 127, 64}, {0, SFX_NALGO - 1, 0},
    {0, 127, 0}, {0, 127, 42}, {0, 127, 60}, {0, 127, 22},
    {0, 127, 50}, {0, 127, 0}, {0, 2, 0}, {0, 4, 0},
    {0, 127, 0}, {0, 127, 0}, {0, 127, 0}, {0, 127, 0},
    {0, 2, 0}, {1, 16, 1}, {0, 5, 2}, {0, 100, 100},
    {0, 127, 100}, {0, 1, 1}, {0, 127, 40}, {0, SFX_NTAG - 1, 0},
    {40, 240, 140}, {0, 3, 2}, {0, 100, 0}, {5, 100, 70},
    {0, 14, 0}, {0, 5, 1}, {1, 4, 1}, {5, 100, 60},
    {0, NELEM(CMPS), 0}, {0, 127, 0}, {0, 127, 0}, {0, 127, 0},
    {0, 63, 0}, {-1, 127, -1}, {1, 32, 1}, {0, 3, 0},
    {0, 127, 90}, {0, 1, 0}, {0, 1, 0}, {-3, 3, 0}, {-12, 12, 0}, {0, 1, 0},
};
typedef struct { int16_t note; uint8_t len, flag; } step_t;      /* note -1 = vide ; flag : 1 accent, 2 slide */
enum { NKEY = 10 };
static struct {
    int16_t v[M_NPARAM];
    const preset2_t *pr;
    step_t st[64];
    int32_t edited;                                     /* 1 = la boucle est à l'utilisateur : un preset ne la change plus */
    /* horloge */
    uint32_t pos, slen;                                 /* échantillons dans le pas, longueur du pas */
    int32_t step, blk, run;
    uint32_t apos, akick;
    /* voix */
    uint32_t age;
    int32_t last[NVOICE], tag[NVOICE], off[NVOICE], pan[NVOICE], tgt[NVOICE];
    int32_t lastp;                                      /* la dernière hauteur jouée (slide) */
    int32_t vpeak;
    /* clavier */
    int16_t key[NKEY]; int32_t nkey, order;
    int32_t ai, aseed;                                  /* arpège : position, hasard */
    int32_t rnote, rstep, rlen;                         /* enregistrement en cours */
    int32_t gain;
    /* LFO, effets */
    uint32_t lph; int32_t lsh, lseed;
    int32_t kenv; uint32_t kph, kinc;
    int32_t ch, cl, cr;                                 /* crush : échantillon tenu */
    uint32_t dw; int32_t dlp[2];
    uint32_t spos; int32_t sidx, sg, srec, sloop;
} M;
enum { TAG_CMP = 1000, TAG_SEQ = 2000, TAG_ARP = 3000 };        /* qui tient la note ; 0..127 = le clavier */

static uint32_t m_step_len(int32_t step)                /* une double croche, avec le swing */
{
    uint32_t l = (uint32_t)FS * 15u / (uint32_t)M.v[M_BPM], sw = l * (uint32_t)M.v[M_SWING] / 300u;
    return step & 1 ? l - sw : l + sw;
}
static int32_t m_seqlen(void) { return 8 << M.v[M_LEN]; }

/* ================================================================ les voix --- */
static void m_free(uint32_t j)
{
    trk[0].v[j].gate = 0;
    if (trk[0].v[j].active)
        trk[0].v[j].stage = 3;
    M.off[j] = 0;
}
static void m_release(int32_t tag)
{
    uint32_t k;
    for (k = 0; k < NVOICE; k++)
        if (trk[0].v[k].gate && M.tag[k] == tag)
            m_free(k);
}
static void m_all_off(void)
{
    uint32_t k;
    for (k = 0; k < NVOICE; k++)
        m_free(k);
}
/* dur : en blocs (0 = jusqu'au relâchement) ; pan -1 = SPREAD décide ; slide : part de la hauteur précédente */
static void m_note(int32_t note, int32_t vel, int32_t tag, int32_t dur, int32_t pan, int32_t slide)
{
    track_t *t = &trk[0];
    uint32_t k, j = 0;
    voice_t *v;
    note = clamp(note, 0, 127);
    if (!M.v[M_VMODE]) {                                /* MONO : une seule voix */
        for (k = 1; k < NVOICE; k++)
            m_free(k);
    } else {
        uint32_t np = sfx_poly(t);                      /* limite de l'algo, comme voice.c trk_nvoice */
        for (k = 0; k < (np ? np : NVOICE); k++) {
            if (!t->v[k].active) {
                j = k;
                break;
            }
            if (t->v[k].age < t->v[j].age)
                j = k;
        }
    }
    v = &t->v[j];
    memset(v, 0, sizeof *v);
    v->note = (uint8_t)note;
    v->vel = (uint8_t)clamp(vel, 1, 127);
    v->gate = v->active = v->stage = 1;
    v->age = ++M.age;
    M.tgt[j] = note * 16;
    v->pitch16 = v->pitch_cur = slide && M.lastp ? M.lastp : note * 16;
    M.lastp = note * 16;
    M.last[j] = 0;
    M.tag[j] = tag;
    M.off[j] = dur;
    M.pan[j] = pan >= 0 ? pan : 128 + (M.age & 1u ? 1 : -1) * M.v[M_SPREAD];
    ENG_SFX.note_on(t, v);
}
static int32_t m_blocks(int32_t p) { return 1 + p * p / 8; }
static int32_t m_env(voice_t *v)
{
    int32_t atk = M.v[M_ATK], rel = M.v[M_REL], sus = M.v[M_SUS] * 132104;
    if (M.v[M_COMPO] && M.v[M_COMPO] != 3) {            /* une composition joue des doubles croches : un son lent n'aurait pas le temps de naître */
        atk = atk > 14 ? 14 : atk;
        rel = rel > 45 ? 45 : rel;
    }
    if (v->stage == 1) {
        v->env += (1 << 24) / m_blocks(atk);
        if (v->env >= 1 << 24) {
            v->env = 1 << 24;
            v->stage = 2;
        }
    } else if (v->stage == 2) {
        v->env += (sus - v->env) / m_blocks(M.v[M_DEC]);
        if (v->env < (1 << 24) / 2000)
            v->stage = 3;
    } else if (v->stage == 3) {
        v->env -= v->env / m_blocks(rel) + 1;
        if (v->env <= (1 << 24) / 2000)
            v->env = v->stage = v->active = 0;
    }
    return v->env >> 9;
}

/* ================================================================ percussions des compositions --- */
/* la caisse : une corde cassée (KARPLUS), à part des 8 voix. Le kick est celui de ta boîte à rythmes, imité ici. */
static struct { alg_ks_t st; int32_t e, pan; } m_sn;
static void m_kick(int32_t vel)
{
    M.kenv = vel * 258;
    M.kph = 0;
    M.kinc = 0x02000000u;                               /* ~340 Hz, qui tombe vers ~45 Hz */
}
static void cmp_drum(int32_t what, int32_t vel, int32_t pan)
{
    if (what == CMP_KICK) {
        m_kick(vel);
        return;
    }
    memset(&m_sn.st, 0, sizeof m_sn.st);
    m_sn.st.seed = (int32_t)(++M.age * 2654435761u) | 1;
    m_sn.e = vel * 200;
    m_sn.pan = pan;
}
static int32_t m_ev[64 * 3];                            /* les 64 dernières notes d'une composition : pas, note, panoramique (écran) */
static uint32_t m_nev;
static void cmp_play(int32_t note, int32_t vel, int32_t len, int32_t pan)
{
    int32_t *e = &m_ev[m_nev++ % 64u * 3u];
    int32_t b = len * (int32_t)M.slen / (int32_t)CTL;
    e[0] = cmp_step;
    e[1] = note;
    e[2] = pan;
    m_note(note + M.v[M_TRANS], vel, TAG_CMP, b > 24 ? b - 20 : b * 5 / 6, clamp(pan, 0, 255), 0);
}

/* ================================================================ boucles de démonstration --- */
/* {pas, note, longueur, drapeau} ; choisies par le preset (loop) tant que l'utilisateur n'a rien enregistré */
typedef struct { uint8_t s, n, l, f; } ev_t;
static const ev_t L_RIFF[] = {{0, 60, 1, 0}, {1, 60, 1, 0}, {2, 72, 1, 1}, {3, 60, 1, 0}, {4, 63, 1, 0}, {5, 60, 1, 0}, {6, 75, 1, 1}, {7, 60, 1, 0},
    {8, 58, 1, 0}, {9, 60, 1, 0}, {10, 72, 1, 0}, {11, 67, 1, 0}, {12, 60, 1, 0}, {13, 84, 1, 1}, {14, 60, 1, 0}, {15, 63, 1, 0}, {16, 60, 1, 0},
    {17, 60, 1, 0}, {18, 72, 1, 1}, {19, 60, 1, 0}, {20, 63, 1, 0}, {21, 60, 1, 0}, {22, 75, 1, 1}, {23, 60, 1, 0}, {24, 58, 1, 0}, {25, 60, 1, 0},
    {26, 72, 1, 0}, {27, 67, 1, 0}, {28, 60, 1, 0}, {29, 84, 1, 1}, {30, 87, 1, 0}, {31, 63, 1, 0}};
static const ev_t L_COUPS[] = {{2, 72, 1, 0}, {5, 79, 1, 0}, {6, 84, 1, 1}, {10, 72, 2, 0}, {13, 86, 1, 1}, {14, 79, 1, 0}, {18, 74, 1, 0}, {21, 91, 1, 0},
    {22, 84, 1, 1}, {26, 77, 3, 1}, {30, 96, 1, 0}, {31, 89, 1, 0}};
static const ev_t L_TENU[] = {{0, 60, 15, 0}, {16, 55, 15, 0}};
static const ev_t L_DRONE[] = {{0, 36, 32, 0}};
static const ev_t L_MELO[] = {{0, 60, 4, 0}, {4, 63, 4, 0}, {8, 67, 4, 0}, {12, 72, 4, 1}, {16, 70, 7, 0}, {24, 58, 7, 0}};
static const ev_t L_NAPPE[] = {{0, 36, 32, 0}, {32, 37, 16, 0}, {48, 32, 16, 0}};
static const ev_t L_BASSE[] = {{0, 48, 6, 1}, {6, 48, 2, 0}, {8, 49, 4, 0}, {12, 48, 4, 0}, {16, 44, 6, 1}, {22, 44, 2, 0}, {24, 53, 2, 0}, {26, 49, 2, 0}, {28, 48, 4, 0}};
static const ev_t L_PERCU[] = {{0, 48, 1, 1}, {3, 60, 1, 0}, {6, 55, 1, 0}, {9, 48, 1, 0}, {12, 63, 1, 0}, {14, 60, 1, 0}, {16, 48, 1, 1}, {18, 55, 1, 0},
    {21, 67, 1, 0}, {24, 60, 1, 0}, {25, 60, 1, 0}, {27, 48, 1, 0}, {29, 72, 1, 0}, {31, 55, 1, 0}};
#define EV(a) a, NELEM(a)
static const struct { const ev_t *e; uint32_t n; uint8_t len; } LOOPS[13] = {
    {EV(L_RIFF), 2}, {EV(L_COUPS), 2}, {EV(L_TENU), 2}, {EV(L_DRONE), 2}, {EV(L_MELO), 2}, {EV(L_RIFF), 2}, {EV(L_RIFF), 2}, {EV(L_RIFF), 2},
    {EV(L_RIFF), 2}, {EV(L_RIFF), 2}, {EV(L_NAPPE), 3}, {EV(L_BASSE), 2}, {EV(L_PERCU), 2}};
static void m_clear(void)
{
    uint32_t i;
    for (i = 0; i < 64; i++) {
        M.st[i].note = -1;
        M.st[i].len = 1;
        M.st[i].flag = 0;
    }
}
static void m_loop(uint32_t l)
{
    uint32_t i;
    if (M.edited)
        return;
    l %= NELEM(LOOPS);
    m_clear();
    for (i = 0; i < LOOPS[l].n; i++) {
        const ev_t *e = &LOOPS[l].e[i];
        M.st[e->s].note = e->n;
        M.st[e->s].len = e->l;
        M.st[e->s].flag = e->f;
    }
    M.v[M_LEN] = LOOPS[l].len;
}

/* ================================================================ réglages <-> moteur --- */
static sfx_patch_t m_pa;                                /* la copie de travail du patch */
static int32_t m_pitch_byte(int32_t s) { return s > 0 ? 64 + (s * 63 + 23) / 24 : 64 - (-s * 63 + 23) / 24; }  /* tronqué par le moteur */
/* où va chaque réglage du son : octet du patch, ou réglage EDIT (0x100 + k) */
static int32_t m_where(int32_t id)
{
    static const uint16_t w[M_LRATE] = {
        [M_FINE] = offsetof(sfx_patch_t, fine), [M_SCOOP] = 0x104,
        [M_MTYPE] = offsetof(sfx_patch_t, mod_type), [M_MAMT] = 0x106, [M_MSPEED] = 0x107, [M_MSHAPE] = offsetof(sfx_patch_t, mod_shape),
        [M_MDELAY] = offsetof(sfx_patch_t, mod_delay), [M_OSC] = offsetof(sfx_patch_t, osc), [M_NOISE] = offsetof(sfx_patch_t, noise),
        [M_RING] = offsetof(sfx_patch_t, ring), [M_ROUGH] = 0x105, [M_CUT] = 0x100, [M_RESO] = 0x101, [M_FENV] = 0x102, [M_FDEC] = 0x103,
        [M_FTYPE] = offsetof(sfx_patch_t, ftype), [M_ACC] = offsetof(sfx_patch_t, accent), [M_VAR] = offsetof(sfx_patch_t, algo)};
    if (id == M_DRIVE)
        return offsetof(sfx_patch_t, drive);
    return id < M_LRATE && w[id] ? w[id] : -1;
}
/* A B C : les potards de l'algo, ou ceux du moteur pour les 4 ondes d'origine */
static int32_t m_abc(int32_t k)
{
    static const int16_t nat[5][3] = {{-1, -1, -1}, {M_CUT, M_RESO, M_DRIVE}, {-2, -3, M_RING}, {M_CUT, M_RESO, M_DRIVE}, {-2, -3, M_NOISE}};
    return nat[M.pr->alg < 0 ? M.pr->nat : 0][k];
}
static int32_t m_get(int32_t id)
{
    int32_t w;
    if (id < 0 || id >= M_NPARAM)
        return 0;
    if (id <= M_C) {
        int32_t r = m_abc(id);
        if (r >= 0)
            return m_get(r);
        if (r == -2)
            return M.pr->nat == 2 ? m_pa.ratio * 8 + 3 : m_pa.ratio * 4 + 1;
        if (r == -3)
            return m_pa.index;
        return ((sfx_part_t *)ENG_MEM(0))->ap[id] >> 8;                          /* la valeur jouée, balayage compris */
    }
    if (id >= M_CA && id <= M_CC)
        return cmp_p[id - M_CA];
    if (id >= M_SNOTE && id <= M_SFLAG) {
        const step_t *s = &M.st[M.v[M_STEP] & 63];
        return id == M_SNOTE ? s->note : id == M_SLONG ? s->len : s->flag;
    }
    w = m_where(id);
    if (w >= 0x100)
        return trk[0].p[P_E0 + (w & 7)];
    return w >= 0 ? ((const uint8_t *)&m_pa)[w] : M.v[id];
}
static void m_compo(int32_t c)
{
    m_all_off();
    M.v[M_COMPO] = (int16_t)c;
    cmp_step = 0;
    for (m_nev = 0; m_nev < 64 * 3; m_nev++)
        m_ev[m_nev] = -9999;
    m_nev = 0;
    cmp_seed = 0x5EED1 + c;
    if (c && CMPS[c - 1].on)
        CMPS[c - 1].on();
    M.pos = 0;
    M.step = 0;
}
static void m_set(int32_t id, int32_t v)
{
    int32_t w;
    if (id < 0 || id >= M_NPARAM)
        return;
    v = clamp(v, M_DESC[id].lo, M_DESC[id].hi);
    if (id <= M_C) {
        int32_t r = m_abc(id);
        if (r >= 0) {
            m_set(r, v);
            return;
        }
        if (r == -2)
            m_pa.ratio = (uint8_t)(M.pr->nat == 2 ? v / 8 : v / 4);
        else if (r == -3)
            m_pa.index = (uint8_t)v;
        else {
            if (m_pa.mv == id + 1)                      /* on touche le potard qui bougeait : il est à toi */
                m_pa.mv = 0;
            (&m_pa.a)[id] = (uint8_t)v;
        }
        sfx_patch_write(0, &m_pa);
        return;
    }
    if (id >= M_CA && id <= M_CC) {
        cmp_p[id - M_CA] = v;
        return;
    }
    if (id >= M_SNOTE && id <= M_SFLAG) {
        step_t *s = &M.st[M.v[M_STEP] & 63];
        if (id == M_SNOTE) s->note = (int16_t)v;
        if (id == M_SLONG) s->len = (uint8_t)v;
        if (id == M_SFLAG) s->flag = (uint8_t)v;
        M.edited = 1;
        return;
    }
    w = m_where(id);
    if (id == M_COMPO) {
        m_compo(v);
        return;
    }
    if (id == M_PLAY || id == M_REC) {
        M.v[id] = (int16_t)v;
        if (id == M_PLAY) {
            m_all_off();
            M.pos = 0;
            M.step = 0;
            M.kenv = 0;
            if (M.v[M_COMPO])
                m_compo(M.v[M_COMPO]);
        }
        return;
    }
    if (id == M_VMODE)
        m_all_off();
    M.v[id] = (int16_t)v;
    if (id == M_PITCH)
        m_pa.pitch = (uint8_t)clamp(m_pitch_byte(v), 0, 127);
    if (w >= 0x100)
        trk[0].p[P_E0 + (w & 7)] = (int16_t)v;
    else if (w >= 0)
        ((uint8_t *)&m_pa)[w] = (uint8_t)v;
    if (w >= 0 || id == M_PITCH)
        sfx_patch_write(0, &m_pa);
}
/* un preset : tout le son d'un coup ; ni la boucle de l'utilisateur, ni la composition, ni l'arpège ne bougent */
static void m_load(uint32_t i)
{
    static const sfx_patch_t nu = SFX_PATCH(SFX_ALGO, 64, 64, 0, 0, SFX_MOD_OFF, 64, 127, 0, 0, SFX_OFF, 64, SFX_ACID, 0, SFX_TAG_NONE);
    static const int8_t nu_e[8] = {127, 0, 0, 64, 0, 0, 0, 64};
    const preset2_t *p = M.pr = &PRESETS[i % NELEM(PRESETS)];
    const uint8_t *e = p->env >= 0 ? M_ENVS[p->env] : SFX_PRESETS[p->pidx].env;
    uint32_t k;
    m_all_off();
    for (k = 0; k < NVOICE; k++)                        /* l'état des voix est celui de l'ancien algo : silence net */
        memset(&trk[0].v[k], 0, sizeof trk[0].v[k]);
    m_pa = p->pidx >= 0 ? SFX_PATCHES[p->pidx] : nu;
    for (k = 0; k < 8; k++)
        trk[0].p[P_E0 + k] = p->pidx >= 0 ? SFX_PRESETS[p->pidx].e[k] : nu_e[k];
    if (p->alg >= 0) {
        m_pa.wave = SFX_ALGO;
        m_pa.alg = (uint8_t)p->alg;
        m_pa.a = p->p[0];
        m_pa.b = p->p[1];
        m_pa.c = p->p[2];
        m_pa.mv = (uint8_t)(p->sw + 1);
        m_pa.mv_to = p->to;
    } else if (p->wave >= 0) {
        m_pa.wave = (uint8_t)p->wave;
        m_pa.ratio = p->nat == 2 ? p->p[0] / 8u : p->p[0] / 4u;
        m_pa.index = p->p[1];
    }
    M.v[M_PITCH] = (int16_t)(((int32_t)m_pa.pitch - 64) * 24 / 63);
    if (p->tr) {
        M.v[M_PITCH] = p->tr;
        m_pa.pitch = (uint8_t)m_pitch_byte(p->tr);
    }
    sfx_patch_write(0, &m_pa);
    for (k = 0; k < 4; k++)
        M.v[M_ATK + k] = e[k];
    M.v[M_REVERB] = p->rev;
    M.v[M_DELAY] = M.v[M_CRUSH] = M.v[M_LDEPTH] = M.v[M_SLMODE] = 0;
    M.v[M_TAG] = m_pa.tag;
    M.gain = p->gain;
    m_loop(p->loop);
    sfx_block(&trk[0]);                                 /* les potards sont à jour tout de suite, même à l'arrêt */
}
static void m_init(void)
{
    uint32_t i;
    memset(&M, 0, sizeof M);
    for (i = 0; i < M_NPARAM; i++)
        M.v[i] = M_DESC[i].def;
    M.lseed = 77;
    M.aseed = 99;
    M.rnote = -1;
    M.sg = 32768;
    m_clear();
    m_load(0);
}

/* ================================================================ clavier et arpège --- */
static void m_rec_on(int32_t n)                         /* REC : boucle lancée = calé sur le pas le plus proche ; arrêtée = pas à pas */
{
    int32_t s, len = m_seqlen();
    M.edited = 1;
    if (M.v[M_PLAY])
        s = (M.step + (M.pos > M.slen / 2u)) % len;
    else {
        s = M.v[M_STEP] % len;
        M.v[M_STEP] = (int16_t)((s + 1) % len);
    }
    M.st[s].note = (int16_t)n;
    M.st[s].len = 1;
    M.st[s].flag = 0;
    M.rnote = M.v[M_PLAY] ? n : -1;
    M.rstep = s;
    M.rlen = M.run;
}
static void m_key(int32_t n, int32_t on)
{
    int32_t i, k = clamp(n + M.v[M_OCT] * 12 + M.v[M_TRANS], 0, 127);
    if (on) {
        cmp_learn(k);
        if (M.nkey < NKEY)
            M.key[M.nkey++] = (int16_t)k;
        if (M.v[M_REC])
            m_rec_on(k);
        if (!M.v[M_AMODE])
            m_note(k, 110, k, 0, -1, 0);
        else if (M.nkey == 1) {
            M.apos = 0xFFFFFFu;                         /* l'arpège part tout de suite */
            M.ai = 0;
        }
        return;
    }
    for (i = 0; i < M.nkey; i++)
        if (M.key[i] == k) {
            for (; i < M.nkey - 1; i++)
                M.key[i] = M.key[i + 1];
            M.nkey--;
            break;
        }
    m_release(k);
    if (M.rnote == k) {                                 /* la durée jouée devient LONG */
        M.st[M.rstep].len = (uint8_t)clamp(M.run - M.rlen + (M.pos > M.slen / 2u), 1, 32);
        M.rnote = -1;
    }
}
/* les notes de l'arpège, dans l'ordre de Felucca (N_AMODE : OFF UP DN UPDN RND ORD REPEAT DNUP UP+8 CONV DIVG PINKY THUMB WALK CHORD) */
static void m_arp(int32_t dur)
{
    int16_t s[NKEY * 4 + 1];
    int32_t n = 0, i, j, o, m = M.v[M_AMODE], k = M.ai, idx = 0, span;
    for (o = 0; o < M.v[M_AOCT]; o++)
        for (i = 0; i < M.nkey; i++)
            s[n++] = (int16_t)(M.key[i] + 12 * o);
    if (!n)
        return;
    if (m != 5)
        for (i = 1; i < n; i++)
            for (j = i; j > 0 && s[j - 1] > s[j]; j--) {
                int16_t t = s[j];
                s[j] = s[j - 1];
                s[j - 1] = t;
            }
    if (m == 8)
        s[n++] = (int16_t)(s[0] + 12 * M.v[M_AOCT]);
    span = n > 1 ? 2 * n - 2 : 1;
    switch (m) {
    case 2: idx = n - 1 - k % n; break;
    case 3: idx = k % span; idx = idx < n ? idx : span - idx; break;
    case 4: idx = (int32_t)((noise32(&M.aseed) >> 16) % (uint32_t)n); break;
    case 6: s[0] = M.key[M.nkey - 1]; idx = 0; break;
    case 7: idx = k % span; idx = n - 1 - (idx < n ? idx : span - idx); break;
    case 9: idx = k % n; idx = idx & 1 ? n - 1 - idx / 2 : idx / 2; break;
    case 10: idx = n - 1 - k % n; idx = idx & 1 ? n - 1 - idx / 2 : idx / 2; break;
    case 11: idx = k & 1 ? n - 1 : (k / 2) % (n > 1 ? n - 1 : 1); break;
    case 12: idx = k & 1 ? 1 + (k / 2) % (n > 1 ? n - 1 : 1) : 0; idx %= n; break;
    case 13: M.order = clamp(M.order + ((noise32(&M.aseed) >> 31) ? 1 : -1), 0, n - 1); idx = M.order; break;
    default: idx = k % n; break;
    }
    if (m == 14)
        for (i = 0; i < M.nkey && i < 4; i++)
            m_note(s[i] + 12 * (k % M.v[M_AOCT]), 105, TAG_ARP, dur, -1, 0);
    else
        m_note(s[idx], k & 3 ? 96 : 116, TAG_ARP, dur, -1, 0);
    M.ai++;
}

/* ================================================================ l'horloge --- */
static const uint8_t M_DEN[6] = {2, 4, 8, 3, 6, 12};    /* 1/8, 1/16, 1/32, 8T, 16T, 32T : pas par noire (comme Felucca) */
static void m_clock(void)
{
    uint32_t arate = (uint32_t)FS * 60u / (uint32_t)M.v[M_BPM] / M_DEN[M.v[M_ARATE]];
    if (M.v[M_AMODE] && M.nkey) {
        M.apos += CTL;
        if (M.apos >= arate) {
            M.apos = M.apos >= 0xFFFFFFu ? 0 : M.apos - arate;
            m_arp((int32_t)(arate / CTL) * M.v[M_AGATE] / 100 + 1);
        }
    }
    if (!M.v[M_PLAY])
        return;
    if (M.pos == 0 || M.pos >= M.slen) {                /* un pas */
        if (M.pos) {                                    /* pas au tout premier : la boucle commence au pas 0 */
            M.pos -= M.slen;
            M.step++;
            M.run++;
        }
        M.slen = m_step_len(M.step);
        if (M.v[M_KICK] && !(M.step & 3))
            m_kick(127);
        if (M.v[M_COMPO]) {
            CMPS[M.v[M_COMPO] - 1].step();
            cmp_step++;
        } else {
            const step_t *s;
            int32_t len = m_seqlen(), i = M.step % len, b = (int32_t)(M.slen / CTL), d;
            const step_t *pv = &M.st[(i + len - 1) % len];
            M.step = i;
            s = &M.st[i];
            if (s->note >= 0) {
                d = s->len > 1 ? (s->len - 1) * b + b * M.v[M_GATE] / 100 : b * M.v[M_GATE] / 100;
                if (s->flag & 2)
                    d = s->len * b + b / 4;             /* slide : lié à la note suivante */
                m_note(s->note + M.v[M_TRANS], s->flag & 1 ? 127 : 92, TAG_SEQ, d + 1, -1, pv->note >= 0 && pv->flag & 2);
            }
        }
    }
    if (M.v[M_COMPO] && CMPS[M.v[M_COMPO] - 1].tick && !(M.blk & 7))
        CMPS[M.v[M_COMPO] - 1].tick();
    M.pos += CTL;
}

/* ================================================================ LFO --- */
static int32_t m_lfo(void)                              /* une valeur par bloc, Q15 ; 0,05 .. ~20 Hz */
{
    uint32_t was = M.lph;
    int32_t r = M.v[M_LRATE];
    M.lph += 155872u + (uint32_t)(r * r) * 3850u;
    if (M.lph < was)
        M.lsh = (int32_t)noise32(&M.lseed) >> 16;
    switch (M.v[M_LWAVE]) {
    case 1: return osc_tri(M.lph);
    case 2: return 32767 - (int32_t)(M.lph >> 16);
    case 3: return M.lph >> 31 ? -32767 : 32767;
    case 4: return M.lsh;
    default: return sine_i(M.lph);
    }
}

/* ================================================================ effets --- */
#define DL_LEN 65536u
static int16_t m_dl[2][DL_LEN];
static int32_t r_buf[2][6][2600], r_lp[2][4], r_pos[2][6];
/* 4 peignes et 2 passe-tout par côté (M. R. Schroeder, JAES 10, 1962) ; dans le firmware : celle de Felucca */
static void m_reverb(int32_t *l, int32_t *r)
{
    static const int16_t len[6] = {1687, 1931, 2053, 2251, 556, 225};
    int32_t fb = 27500, wet = M.v[M_REVERB], *io[2] = {l, r}, side, i, k;
    if (!wet)
        return;
    if (m_pa.wave == SFX_ALGO && ALGS[m_pa.alg].run == alg_lpad)                            /* Z de LORENZ : la salle grandit et rétrécit */
        fb = clamp(24500 + (alg_lz.z >> 12) / 2, 24500, 31000);
    for (side = 0; side < 2; side++)
        for (i = 0; i < (int32_t)CTL; i++) {
            int32_t x = clamp(io[side][i], -100000, 100000) >> 3, y = 0;
            for (k = 0; k < 4; k++) {
                int32_t *b = r_buf[side][k], *p = &r_pos[side][k], d = b[*p];
                r_lp[side][k] += (d - r_lp[side][k]) >> 1;
                b[*p] = clamp(x + (((r_lp[side][k] >> 2) * (fb >> 2)) >> 11), -200000, 200000);
                if (++*p >= len[k] + side * 23)
                    *p = 0;
                y += d;
            }
            for (k = 4; k < 6; k++) {
                int32_t *b = r_buf[side][k], *p = &r_pos[side][k], d = b[*p];
                b[*p] = clamp(y + d / 2, -400000, 400000);
                y = d - y;
                if (++*p >= len[k] + side * 23)
                    *p = 0;
            }
            io[side][i] = (io[side][i] * (160 - wet)) / 160 + clamp(y, -400000, 400000) * wet / 256;
        }
}
static void m_delay(int32_t *l, int32_t *r)             /* écho en ping-pong, 3 doubles croches */
{
    uint32_t d = (uint32_t)FS * 45u / (uint32_t)M.v[M_BPM], i;
    int32_t w = M.v[M_DELAY];
    d = d > DL_LEN - 1u ? DL_LEN - 1u : d;
    for (i = 0; i < CTL; i++, M.dw++) {
        int32_t a = m_dl[0][(M.dw - d) & (DL_LEN - 1u)] * 2, b = m_dl[1][(M.dw - d) & (DL_LEN - 1u)] * 2, in = (l[i] + r[i]) / 2;
        M.dlp[0] += (a - M.dlp[0]) >> 1;
        M.dlp[1] += (b - M.dlp[1]) >> 1;
        m_dl[0][M.dw & (DL_LEN - 1u)] = (int16_t)clamp((w ? in / 2 : 0) + M.dlp[1] / 4, -32767, 32767);
        m_dl[1][M.dw & (DL_LEN - 1u)] = (int16_t)clamp(M.dlp[0] / 4, -32767, 32767);
        l[i] += a * w / 128;
        r[i] += b * w / 128;
    }
}
static void m_crush(int32_t *l, int32_t *r)             /* moins de bits, et un échantillon sur n */
{
    int32_t c = M.v[M_CRUSH], sh = c / 11, hold = 1 + c * c / 1100, i;
    if (!c)
        return;
    for (i = 0; i < (int32_t)CTL; i++) {
        if (++M.ch >= hold) {
            M.ch = 0;
            M.cl = l[i] / (1 << sh) * (1 << sh);
            M.cr = r[i] / (1 << sh) * (1 << sh);
        }
        l[i] = M.cl;
        r[i] = M.cr;
    }
}
/* SLICER : les 16 motifs de Felucca (slicer.c), bit k = pas k ouvert */
static const uint16_t M_SLPATS[16] = {0x5555, 0xB6DB, 0x5249, 0xB777, 0x6D6D, 0x0F0F, 0x1111, 0x54A5, 0x5333, 0xA929, 0xAAFF, 0xD501, 0xAAAA, 0xAB6B, 0xBB5D, 0x7597};
static int32_t s_buf[2][8192];
static void m_slice(int32_t *l, int32_t *r)
{
    uint32_t len = (uint32_t)FS * 60u / (uint32_t)M.v[M_BPM] / M_DEN[M.v[M_SLRATE]], i;
    int32_t dep = M.v[M_SLDEPTH] * 32768 / 100, mode = M.v[M_SLMODE], open;
    for (i = 0; i < CTL; i++) {
        if (++M.spos >= len) {
            M.spos = 0;
            M.sidx = (M.sidx + 1) & 15;
            M.srec = 0;
        }
        if (!mode)
            continue;
        open = M_SLPATS[M.v[M_SLPAT] - 1] >> M.sidx & 1;
        M.sg += clamp((open ? 32768 : 32768 - dep) - M.sg, -256, 256);
        if (mode == 1) {
            l[i] = (l[i] >> 7) * (M.sg >> 8);
            r[i] = (r[i] >> 7) * (M.sg >> 8);
        } else if (open) {                              /* STUT : un pas ouvert est enregistré... */
            if (M.srec < 8192) {
                s_buf[0][M.srec] = l[i];
                s_buf[1][M.srec++] = r[i];
            }
        } else {                                        /* ... un pas fermé le rejoue, fenêtré */
            int32_t g = clamp((int32_t)M.spos, 0, 128) * clamp((int32_t)(len - M.spos), 0, 128) / 128;
            uint32_t p = M.spos & 8191u;
            l[i] = l[i] / 128 * (128 - g * (dep >> 8) / 128) + s_buf[0][p] / 128 * (g * (dep >> 8) / 128);
            r[i] = r[i] / 128 * (128 - g * (dep >> 8) / 128) + s_buf[1][p] / 128 * (g * (dep >> 8) / 128);
        }
    }
}

/* ================================================================ un bloc de CTL trames, stéréo entrelacée 16 bits --- */
static void m_block(int16_t *out)
{
    track_t *t = &trk[0];
    int32_t l[CTL], r[CTL], vo[CTL], lfo, dep = M.v[M_LDEPTH], dst = M.v[M_LDEST];
    uint32_t i, k;
    memset(l, 0, sizeof l);
    memset(r, 0, sizeof r);
    m_clock();
    M.blk++;
    lfo = m_lfo();
    ENG_SFX.block(t);
    for (k = 0; k < NVOICE; k++) {
        voice_t *v = &t->v[k];
        vmod_t m;
        int32_t a, pan, pl, pr;
        if (!v->active)
            continue;
        if (M.off[k] && --M.off[k] == 0)
            m_free(k);
        a = m_env(v);
        if (!v->active)
            continue;
        v->pitch16 += clamp(M.tgt[k] - v->pitch16, -3, 3);                                  /* slide : une octave en ~45 ms */
        memset(&m, 0, sizeof m);
        m.pitch16 = clamp(v->pitch16 + (dst == 0 ? (lfo * dep >> 15) * 192 / 127 : 0), 0, 2047);
        m.inc = pitch_inc((uint32_t)m.pitch16);
        m.amp0 = M.last[k];
        m.amp1 = m.envq15 = mulq15(a, 16000 + v->vel * 132);
        m.shape = (64 << 8) + (dst == 1 ? (lfo * dep >> 15) * 96 : 0);
        M.last[k] = m.amp1;
        memset(vo, 0, sizeof vo);
        ENG_SFX.render(t, v, vo, CTL, &m);
        pan = clamp(M.pan[k] + (dst == 2 ? lfo * dep >> 15 : 0), 0, 255);
        pr = pan + 1;
        pl = 256 - pr;
        for (i = 0; i < CTL; i++) {
            int32_t av = vo[i] < 0 ? -vo[i] : vo[i];
            M.vpeak = av > M.vpeak ? av : M.vpeak;
            l[i] += (vo[i] * pl) >> 7;
            r[i] += (vo[i] * pr) >> 7;
        }
    }
    for (i = 0; i < CTL; i++) {                         /* niveau du preset et VOLUME (100 = x 1) */
        l[i] = clamp(l[i], -200000, 200000) / 16 * (M.gain * M.v[M_VOLUME] / 100) / 16;
        r[i] = clamp(r[i], -200000, 200000) / 16 * (M.gain * M.v[M_VOLUME] / 100) / 16;
        l[i] = clamp(l[i], -150000, 150000);
        r[i] = clamp(r[i], -150000, 150000);
    }
    if (m_sn.e > 60) {                                  /* la caisse */
        alg_in_t in = {pitch_inc(50 * 16), {127 << 8, 90 << 8, 0}, 110, 1};
        alg_ks(&m_sn.st, &in, vo, CTL);
        for (i = 0; i < CTL; i++) {
            int32_t x = (vo[i] * (m_sn.e >> 2)) >> 14;
            l[i] += (x * (256 - m_sn.pan)) >> 8;
            r[i] += (x * m_sn.pan) >> 8;
        }
        m_sn.e -= m_sn.e / 60;
    }
    m_crush(l, r);
    m_slice(l, r);
    m_delay(l, r);
    m_reverb(l, r);
    for (i = 0; i < CTL; i++) {
        int32_t kk = 0;
        if (M.kenv > 40) {
            kk = (sine_i(M.kph) * (M.kenv >> 1)) >> 15;
            M.kph += M.kinc;
            M.kinc -= (M.kinc - 0x00430000u) >> 9;
            if (!(i & 3u))
                M.kenv -= (M.kenv >> 11) + 1;
        }
        out[i * 2] = (int16_t)(softclip(clamp(l[i] + kk, -65000, 65000)) * M.v[M_MASTER] / 127);
        out[i * 2 + 1] = (int16_t)(softclip(clamp(r[i] + kk, -65000, 65000)) * M.v[M_MASTER] / 127);
    }
}

/* ================================================================ ce que l'écran dessine --- */
/* 0 inc / 256, 1 position du scope, 2 pas, 3 registre ; 4..67 état de l'algo ; 70.. état de la composition */
static int32_t m_view[200];
static int32_t *m_look(void)
{
    uint32_t vi = 0, k;
    const void *s;
    int32_t *o = m_view + 4, *c = m_view + 70;
    void (*run)(void *, const alg_in_t *, int32_t *, uint32_t) = m_pa.wave == SFX_ALGO ? ALGS[m_pa.alg].run : 0;
    for (k = 1; k < NVOICE; k++)
        if (trk[0].v[k].age > trk[0].v[vi].age)
            vi = k;
    s = sfx_alg_state((sfx_part_t *)ENG_MEM(0), vi);
    m_view[0] = (int32_t)(m_scope_inc >> 8);
    m_view[1] = m_scope_w;
    m_view[2] = M.v[M_PLAY] ? M.step : -1;
    m_view[3] = run == alg_rungler ? ((const alg_rung_t *)s)->reg : 0;
    if (!run) {                                         /* onde du moteur : enveloppe du filtre, indice FM en cours, RATIO */
        o[0] = trk[0].v[vi].active ? trk[0].v[vi].s[0] >> 12 : -1;
        o[1] = ((const sfx_part_t *)ENG_MEM(0))->vx[vi].kprev;
        o[2] = SFX_RATIO_Q12[m_pa.ratio & 15];
    }
    if (run == alg_terrain) {
        const alg_terrain_t *a = s;
        uint32_t m = 1u + (uint32_t)m_get(M_A) / 26u;
        o[0] = (int32_t)(a->cx * 32u >> 16);
        o[1] = (int32_t)(a->cy * 32u >> 16);
        o[2] = (int32_t)((a->p2 - m * a->p1) >> 16);
    }
    if (run == alg_band)
        for (k = 0; k < 4; k++)
            o[k] = trk[0].v[vi].active ? ((const alg_band_t *)s)->y1[k] : 0;
    if (run == alg_phisem)
        o[0] = trk[0].v[vi].active ? ((const alg_phisem_t *)s)->e : 0;
    if (run == alg_ks) {                                /* la boucle en 64 points, et la place de la tête dans la période */
        const alg_ks_t *a = s;
        uint32_t p8 = 0xFFFFFFFFu / ((m_scope_inc >> 8) | 1u);
        while (p8 > (ALG_KN - 3u) << 8)
            p8 /= 2u;
        p8 = p8 < 512u ? 512u : p8;
        m_view[3] = (int32_t)(((a->w - 1u) << 8) % p8 * (0xFFFFFFFFu / p8) >> 16);
        for (k = 0; k < 64; k++)
            o[k] = trk[0].v[vi].active ? a->d[(a->w - 1u - (k * p8 >> 14)) & (ALG_KN - 1u)] : 0;
    }
    if (run == alg_gendyn)
        for (k = 0; k < 16; k++)
            o[k] = ((const alg_gendyn_t *)s)->amp[k];
    if (run == alg_mesh)
        for (k = 0; k < 64; k++)
            o[k] = ((const alg_mesh_t *)s)->u[((const alg_mesh_t *)s)->cur][ALG_MW + 1u + k % 8u + k / 8u * ALG_MW] >> 8;
    if (run == alg_addi)
        for (k = 0; k < 16; k++)
            o[k] = ((const alg_addi_t *)s)->e[k] >> 12;
    if (run == alg_cross)
        for (k = 0; k < ALG_NBAND; k++)
            o[k] = alg_cross_view[k];
    if (run == alg_sub)
        for (k = 0; k < ALG_NSUB * 2; k++)
            o[k] = alg_sub_view[k];
    if (run == alg_lpad) {
        o[0] = alg_lz.x >> 12;
        o[1] = alg_lz.y >> 12;
        o[2] = alg_lz.z >> 12;
    }
    c[0] = cmp_step;
    c[1] = cmp_mk.n;
    for (k = 0; k < 3; k++) {
        c[2 + k] = cmp_mk.hist[k];
        c[5 + k * 3] = cmp_eu[k].n;
        c[6 + k * 3] = cmp_eu[k].k;
        c[7 + k * 3] = cmp_eu[k].i;
    }
    c[14] = cmp_mo.n;
    for (k = 0; k < 8; k++)
        c[16 + k] = cmp_ce.g[k];
    for (k = 0; k < 6; k++) {
        c[24 + k * 2] = cmp_bo.bx[k];
        c[25 + k * 2] = cmp_bo.by[k];
    }
    for (k = 0; k < 40; k++)
        c[36 + k] = cmp_ls.len ? cmp_ls.s[0][(cmp_ls.pos + (int32_t)k) % cmp_ls.len] : 0;
    /* les voix : note, panoramique (0 = éteinte) */
    for (k = 0; k < NVOICE; k++) {
        c[80 + k * 2] = trk[0].v[k].active ? trk[0].v[k].note : 0;
        c[81 + k * 2] = M.pan[k];
    }
    c[100] = (int32_t)M.age;
    return m_view;
}
