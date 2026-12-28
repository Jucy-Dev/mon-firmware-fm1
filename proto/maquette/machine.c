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
    M_STEP, M_SNOTE, M_SLONG, M_SFLAG,                                          /* STEP */
    M_MASTER, M_REC, M_PLAY, M_OCT, M_TRANS, M_KICK,
    M_PATT, M_PSND, M_PBPM, M_PSTART,                                           /* PATT */
    M_NPARAM
};
static const struct { int16_t lo, hi, def; } M_DESC[M_NPARAM] = {
    {0, 127, 64}, {0, 127, 64}, {0, 127, 0}, {-24, 24, 0}, {0, 127, 64}, {0, 127, 0},
    {0, SFX_NMOD - 1, 0}, {0, 127, 0}, {0, 127, 64}, {0, 127, 64}, {0, 127, 0},
    {0, 127, 127}, {0, 127, 0}, {0, 127, 0}, {0, 127, 0},
    {0, 127, 127}, {0, 127, 0}, {0, 127, 0}, {0, 127, 64}, {0, SFX_NFILT - 1, SFX_OFF}, {0, 127, 64}, {0, SFX_NALGO - 1, 0},
    {0, 127, 0}, {0, 127, 42}, {0, 127, 60}, {0, 127, 22},
    {0, 127, 50}, {0, 127, 0}, {0, 17, 0}, {0, 4, 0},
    {0, 127, 0}, {0, 127, 0}, {0, 127, 0}, {0, 127, 0},
    {0, 2, 0}, {1, 16, 1}, {0, 5, 2}, {0, 100, 100},
    {0, 127, 100}, {0, 1, 1}, {0, 127, 40}, {0, SFX_NTAG - 1, 0},
    {40, 240, 140}, {0, 3, 2}, {0, 100, 0}, {5, 100, 70},
    {0, 14, 0}, {0, 5, 1}, {1, 4, 1}, {5, 100, 60},
    {0, 63, 0}, {-1, 127, -1}, {1, 32, 1}, {0, 3, 0},
    {0, 127, 90}, {0, 1, 0}, {0, 1, 0}, {-3, 3, 0}, {-12, 12, 0}, {0, 1, 0},
    {0, 15, 0}, {0, 1, 1}, {0, 1, 0}, {0, 1, 0},             /* TEMPO sur GARDE : la boîte à rythmes ne change pas de tempo */
};
typedef struct { int16_t note[4]; uint8_t len, flag; } step_t;   /* jusqu'à 4 notes, -1 = vide, les pleines d'abord ; flag : 1 accent, 2 slide */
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
    int32_t vpeak, peak;
    /* clavier */
    int16_t key[NKEY]; int32_t nkey, order;
    int32_t ai, aseed;                                  /* arpège : position, hasard */
    int32_t rk[NKEY], rkn, rstep, rlen;                 /* enregistrement en cours : les touches tenues de l'accord, son pas */
    int32_t gain;
    /* LFO, effets */
    uint32_t lph; int32_t lsh, lseed, lfy;
    int32_t kenv; uint32_t kph, kinc;
    int32_t ch, cl, cr;                                 /* crush : échantillon tenu */
    uint32_t dw; int32_t dlp[2];
    uint32_t spos; int32_t sidx, sg, srec, sloop;
} M;
enum { TAG_SEQ = 2000, TAG_ARP = 3000 };        /* qui tient la note ; 0..127 = le clavier */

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

/* le kick de ta boîte à rythmes, imité, pour juger un son dans le mix */
static void m_kick(int32_t vel)
{
    M.kenv = vel * 258;
    M.kph = 0;
    M.kinc = 0x02000000u;                               /* ~340 Hz, qui tombe vers ~45 Hz */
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
/* la note la plus grave d'un pas (hi : la plus aiguë), -1 = vide */
static int32_t m_note_end(const step_t *s, int32_t hi)
{
    int32_t k, r = s->note[0];
    for (k = 1; k < 4 && s->note[k] >= 0; k++)
        r = (hi ? s->note[k] > r : s->note[k] < r) ? s->note[k] : r;
    return r;
}
static void m_one_note(step_t *s, int32_t n)
{
    s->note[0] = (int16_t)n;
    s->note[1] = s->note[2] = s->note[3] = -1;
}
static void m_clear(void)
{
    uint32_t i;
    for (i = 0; i < 64; i++) {
        m_one_note(&M.st[i], -1);
        M.st[i].len = 1;
        M.st[i].flag = 0;
    }
    M.rkn = 0;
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
        m_one_note(&M.st[e->s], e->n);
        M.st[e->s].len = e->l;
        M.st[e->s].flag = e->f;
    }
    M.v[M_LEN] = LOOPS[l].len;
}

/* ================================================================ les 16 patterns, en RAM --- */
/* un pattern garde la boucle (pas, LEN, SWING, GATE, TRANSPOSE), le son retouché et le tempo. L'arpège, l'octave et le volume général restent
 * où ils sont : ce sont des gestes de jeu. */
enum { NPAT = 16 };
typedef struct {
    step_t st[64];
    int16_t v[M_NPARAM], e[8];
    sfx_patch_t pa;
    const preset2_t *pr;                                /* 0 = case libre */
    int32_t gain;
} pat_t;
static struct {
    pat_t p[NPAT];
    int32_t cur, next;                                  /* celui en cours ; celui qui attend, ou -1 */
    step_t base[64];                                    /* la boucle d'un pattern effacé : tant qu'on n'y touche pas, rien à perdre */
    int32_t base_len;                                   /* son LEN ; -1 = aucune */
} MP;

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
    if (id >= M_SNOTE && id <= M_SFLAG) {
        const step_t *s = &M.st[M.v[M_STEP] & 63];
        return id == M_SNOTE ? m_note_end(s, 0) : id == M_SLONG ? s->len : s->flag;
    }
    w = m_where(id);
    if (w >= 0x100)
        return trk[0].p[P_E0 + (w & 7)];
    return w >= 0 ? ((const uint8_t *)&m_pa)[w] : M.v[id];
}
/* l'accord qu'on enregistre est fini ; boucle arrêtée, le marqueur avance (sauf si on a choisi un autre pas entre-temps) */
static void m_rec_end(void)
{
    if (M.rkn && !M.v[M_PLAY] && M.v[M_STEP] == M.rstep)
        M.v[M_STEP] = (int16_t)((M.rstep + 1) % m_seqlen());
    M.rkn = 0;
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
    if (id >= M_SNOTE && id <= M_SFLAG) {
        step_t *s = &M.st[M.v[M_STEP] & 63];
        if (id == M_SNOTE) {                            /* un accord bouge d'un bloc ; l'aiguë s'arrête à 127 */
            int32_t k, d = v < 0 || s->note[0] < 0 ? 0 : clamp(v - m_note_end(s, 0), -127, 127 - m_note_end(s, 1));
            if (v < 0 || s->note[0] < 0)
                m_one_note(s, v);
            for (k = 0; k < 4; k++)
                s->note[k] = (int16_t)(s->note[k] < 0 ? -1 : s->note[k] + d);
        }
        if (id == M_SLONG) s->len = (uint8_t)v;
        if (id == M_SFLAG) s->flag = (uint8_t)v;
        M.edited = 1;
        return;
    }
    w = m_where(id);
    if (id == M_PLAY || id == M_REC) {
        m_rec_end();
        M.v[id] = (int16_t)v;
        if (id == M_PLAY) {
            MP.next = -1;
            m_all_off();
            M.pos = 0;
            M.step = 0;
            M.kenv = 0;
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
/* un preset : tout le son d'un coup ; ni la boucle de l'utilisateur, ni l'arpège ne bougent */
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
static void m_pat_save(int32_t n)
{
    pat_t *p = &MP.p[n & (NPAT - 1)];
    uint32_t k;
    memcpy(p->st, M.st, sizeof p->st);
    memcpy(p->v, M.v, sizeof p->v);
    for (k = 0; k < 8; k++)
        p->e[k] = trk[0].p[P_E0 + k];
    p->pa = m_pa;
    p->pr = M.pr;
    p->gain = M.gain;
    MP.cur = n & (NPAT - 1);
    M.edited = 1;                                       /* un preset ne remplace plus cette boucle */
}
/* la boucle, puis le son (SON) et le tempo (TEMPO) s'ils sont sur CHANGE */
static void m_pat_apply(int32_t n)
{
    static const uint8_t loop[4] = {M_LEN, M_SWING, M_GATE, M_TRANS};
    const pat_t *p = &MP.p[n];
    uint32_t k;
    MP.cur = n;
    MP.next = -1;
    m_release(TAG_SEQ);
    memcpy(M.st, p->st, sizeof p->st);
    M.edited = 1;
    M.rkn = 0;                                          /* une note en cours d'enregistrement était pour l'ancienne boucle */
    for (k = 0; k < 4; k++)
        M.v[loop[k]] = p->v[loop[k]];
    if (M.v[M_PBPM])
        M.v[M_BPM] = p->v[M_BPM];
    if (!M.v[M_PSND])
        return;
    m_all_off();
    if (p->pa.wave != m_pa.wave || p->pa.alg != m_pa.alg)
        for (k = 0; k < NVOICE; k++)                    /* comme m_load : l'état des voix est celui de l'ancien algo */
            memset(&trk[0].v[k], 0, sizeof trk[0].v[k]);
    for (k = M_A; k <= M_TAG; k++)
        M.v[k] = p->v[k];
    for (k = 0; k < 8; k++)
        trk[0].p[P_E0 + k] = p->e[k];
    m_pa = p->pa;
    M.pr = p->pr;
    M.gain = p->gain;
    sfx_patch_write(0, &m_pa);
    sfx_block(&trk[0]);
}
/* à l'arrêt : tout de suite. En lecture : m_clock le lance au bon pas. n < 0 : plus rien n'attend */
static void m_pat_go(int32_t n)
{
    if (n >= NPAT || (n >= 0 && !MP.p[n].pr))
        return;
    if (n < 0 || M.v[M_PLAY]) {
        MP.next = n < 0 ? -1 : n;
        return;
    }
    m_pat_apply(n);
    m_set(M_PLAY, 1);
}
static int32_t m_loop_same(const step_t *a, int32_t len)
{
    int32_t i, k;
    for (i = 0; i < 64; i++) {
        for (k = 0; k < 4; k++)
            if (a[i].note[k] != M.st[i].note[k])
                return 0;
        if (a[i].len != M.st[i].len || a[i].flag != M.st[i].flag)
            return 0;
    }
    return len == M.v[M_LEN];
}
/* des notes seraient perdues ? Un son retouché ne compte pas : en jouant, on tourne les potards sans arrêt */
static int32_t m_pat_dirty(void)
{
    const pat_t *p = &MP.p[MP.cur];
    int32_t i, any = 0;
    if (p->pr)
        return !m_loop_same(p->st, p->v[M_LEN]);
    for (i = 0; i < 64; i++)
        any |= M.st[i].note[0] >= 0;
    return M.edited && any && !m_loop_same(MP.base, MP.base_len);
}
/* la case redevient libre ; si c'est le pattern en cours, sa boucle continue de jouer */
static void m_pat_erase(int32_t n)
{
    n &= NPAT - 1;
    if (MP.next == n)
        MP.next = -1;
    if (n == MP.cur && !m_pat_dirty()) {
        memcpy(MP.base, M.st, sizeof MP.base);
        MP.base_len = M.v[M_LEN];
    }
    memset(&MP.p[n], 0, sizeof MP.p[n]);
}
static void m_init(void)
{
    uint32_t i;
    memset(&MP, 0, sizeof MP);
    MP.next = MP.base_len = -1;
    memset(&M, 0, sizeof M);
    for (i = 0; i < M_NPARAM; i++)
        M.v[i] = M_DESC[i].def;
    M.lseed = 77;
    M.aseed = 99;
    M.sg = 32768;
    m_clear();
    m_load(0);
}

/* ================================================================ clavier et arpège --- */
static void m_rec_on(int32_t n)                         /* REC : boucle lancée = calé sur le pas le plus proche ; arrêtée = pas à pas */
{
    int32_t s, len = m_seqlen(), k, t = clamp(n - M.v[M_TRANS], 0, 127);    /* la boucle est rejouée avec TRANSPOSE : pas deux fois */
    step_t *st;
    M.edited = 1;
    if (M.v[M_PLAY])
        s = (M.step + (M.pos > M.slen / 2u)) % len;
    else
        s = M.rkn ? M.rstep : M.v[M_STEP] % len;
    st = &M.st[s];
    if (M.v[M_VMODE] && st->note[0] >= 0 && (M.v[M_PLAY] || M.rkn)) {   /* un accord : une note de plus, 4 au plus */
        for (k = 0; k < 4 && st->note[k] >= 0 && st->note[k] != t; k++)
            ;
        if (k < 4)
            st->note[k] = (int16_t)t;
        else if (M.v[M_PLAY])                           /* plein : en jouant, la dernière est remplacée (comme seq.c rec_note) */
            st->note[3] = (int16_t)t;
    } else {
        m_one_note(st, t);
        st->len = 1;
        st->flag = 0;
    }
    if (!M.rkn || M.rstep != s) {
        M.rkn = 0;
        M.rlen = M.run;
    }
    M.rstep = s;
    if (M.rkn < NKEY)
        M.rk[M.rkn++] = n;
    if (!M.v[M_PLAY] && !M.v[M_VMODE])                  /* MONO : une touche, un pas */
        m_rec_end();
}
static void m_key(int32_t n, int32_t on)
{
    int32_t i, k = clamp(n + M.v[M_OCT] * 12 + M.v[M_TRANS], 0, 127);
    if (on) {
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
    for (i = 0; i < M.rkn && M.rk[i] != k; i++)
        ;
    if (i == M.rkn)
        return;
    if (M.rkn > 1) {                                    /* d'autres touches de l'accord sont encore tenues */
        M.rk[i] = M.rk[--M.rkn];
        return;
    }
    if (M.v[M_PLAY])                                    /* la durée jouée devient LONG */
        M.st[M.rstep].len = (uint8_t)clamp(M.run - M.rlen + (M.pos > M.slen / 2u), 1, 32);
    m_rec_end();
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
    const step_t *s, *pv;
    int32_t len, i, b, d;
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
            /* FIN : à la fin de la boucle, au pas 1. DIRECT : dès ce pas, sans revenir au pas 1, donc toujours calé sur la boîte à rythmes */
            if (MP.next >= 0 && (M.v[M_PSTART] || M.step >= m_seqlen())) {
                M.step = M.step >= m_seqlen() ? 0 : M.step;
                m_pat_apply(MP.next);
            }
        }
        M.slen = m_step_len(M.step);
        len = m_seqlen();
        i = M.step % len;
        b = (int32_t)(M.slen / CTL);
        pv = &M.st[(i + len - 1) % len];
        if (M.v[M_KICK] && !(M.step & 3))
            m_kick(127);
        M.step = i;
        s = &M.st[i];
        if (s->note[0] >= 0) {
            int32_t k, from = M.lastp;
            d = s->len > 1 ? (s->len - 1) * b + b * M.v[M_GATE] / 100 : b * M.v[M_GATE] / 100;
            if (s->flag & 2)
                d = s->len * b + b / 4;             /* slide : lié à la note suivante */
            for (k = 0; k < 4 && s->note[k] >= 0; k++) {
                M.lastp = from;                         /* slide : tout l'accord part de la note d'avant */
                m_note(s->note[k] + M.v[M_TRANS], s->flag & 1 ? 127 : 92, TAG_SEQ, d + 1, -1, pv->note[0] >= 0 && pv->flag & 2);
            }
        }
    }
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

/* DEST au-delà de VOLUME : le réglage bouge le temps du bloc, puis m_lfo_end le remet (le calcul de firmware/src/tox_play.c) */
static struct { int16_t *p; uint8_t *b; int16_t keep; } m_lf;
static void m_lfo_begin(int32_t lfo)
{
    static const uint8_t x[11] = {M_RESO, M_FENV, M_FDEC, M_ROUGH, M_MAMT, M_ATK, M_DEC, M_SUS, M_REL, M_DELAY, M_REVERB};
    int32_t d = M.v[M_LDEST], id, w = -1, hi = 127, v;
    m_lf.p = 0;
    m_lf.b = 0;
    if (d < 4 || !M.v[M_LDEPTH]) {
        M.lfy = 0;
        return;
    }
    id = d < 7 ? m_abc(d - 4) : x[d - 7];
    if (id == -1)
        w = (int32_t)offsetof(sfx_patch_t, a) + d - 4;
    else if (id == -2) {
        w = offsetof(sfx_patch_t, ratio);
        hi = M.pr->nat == 2 ? 15 : 31;
    } else
        w = id == -3 ? (int32_t)offsetof(sfx_patch_t, index) : m_where(id);
    M.lfy += (lfo - M.lfy) / 4;
    v = (M.lfy * M.v[M_LDEPTH] / 32768) * (hi + 1) * 3 / 512;
    if (w >= 0 && w < 0x100) {
        m_lf.b = (uint8_t *)&sfx_sync(&trk[0])->pa + w;
        m_lf.keep = *m_lf.b;
        *m_lf.b = (uint8_t)clamp(m_lf.keep + v, 0, hi);
    } else {
        m_lf.p = w >= 0x100 ? &trk[0].p[P_E0 + (w & 7)] : &M.v[id];
        m_lf.keep = *m_lf.p;
        *m_lf.p = (int16_t)clamp(m_lf.keep + v, 0, hi);
    }
}
static void m_lfo_end(void)
{
    if (m_lf.b)
        *m_lf.b = (uint8_t)m_lf.keep;
    if (m_lf.p)
        *m_lf.p = m_lf.keep;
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
    m_lfo_begin(lfo);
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
        if (dst == 3)                                   /* VOLUME : du plein niveau au silence */
            m.amp1 = mulq15(m.amp1, 32767 - mulq15((lfo + 32768) >> 1, dep * 258));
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
    m_crush(l, r);
    m_slice(l, r);
    for (i = 0; i < CTL; i++) {                         /* la crête de la piste, avant les effets, comme fx.c mix_part */
        M.peak = l[i] > M.peak ? l[i] : -l[i] > M.peak ? -l[i] : M.peak;
        M.peak = r[i] > M.peak ? r[i] : -r[i] > M.peak ? -r[i] : M.peak;
    }
    m_delay(l, r);
    m_reverb(l, r);
    m_lfo_end();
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
/* 2 : le pas qui joue ; 3 : pattern en cours ; 4 : le suivant, ou -1 ; 5 : cases pleines, un bit chacune ; 6 : des notes pas sauvées ;
 * 7 : le preset joué ; 8..23 : celui de chaque pattern, ou -1 ; 24..39 : sa longueur ; 70..85 : les 8 voix, note (0 = éteinte), panoramique. (Le reste du tableau ne sert plus : les animations sont faites en C) */
static int32_t m_view[90];
static int32_t *m_look(void)
{
    uint32_t k;
    int32_t *c = m_view + 70;
    m_view[2] = M.v[M_PLAY] ? M.step : -1;
    m_view[3] = MP.cur;
    m_view[4] = MP.next;
    m_view[5] = 0;
    m_view[6] = m_pat_dirty();
    m_view[7] = (int32_t)(M.pr - PRESETS);
    for (k = 0; k < NPAT; k++) {
        const pat_t *p = &MP.p[k];
        m_view[5] |= p->pr ? 1 << k : 0;
        m_view[8 + k] = p->pr ? (int32_t)(p->pr - PRESETS) : -1;
        m_view[24 + k] = 8 << p->v[M_LEN];
    }
    for (k = 0; k < NVOICE; k++) {
        c[k * 2] = trk[0].v[k].active ? trk[0].v[k].note : 0;
        c[1 + k * 2] = M.pan[k];
    }
    return m_view;
}
