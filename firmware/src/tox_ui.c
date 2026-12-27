/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* L'interface TOXIC : tout l'écran, tous les boutons et tous les potards. Elle prend la place de celle de Felucca (main.c appelle tox_input,
 * tox_leds et tox_draw au lieu de ui_input, ui_leds et ui_draw). C'est la maquette jouable (proto/maquette/maquette.html) écrite en C et en
 * entiers : mêmes pages, mêmes positions, mêmes couleurs, même police. Description : docs/interface/README.md.
 *
 * Ce fichier tourne dans la boucle principale, jamais dans l'interruption audio. Il écrit des variables simples (trk[0].p[], song.g[], le patch,
 * tox.*) que le rendu lit ; un changement de plusieurs valeurs à la fois se fait sous fm1_irq_off().
 *
 * SAUVEGARDE : les 16 patterns ont leur place en flash (tox_patt.c). Pour le reste, l'autosave de Felucca garde déjà les 4 pistes ; on y range, dans des champs qui existent :
 *   piste 1 : preset = rang dans la liste de l'algo ; ses pas = la boucle ;    piste 2 (muette) : preset = l'algo.
 * Les pistes 2 à 4 sont muettes et gardent les moteurs de la version 1.0 : c'est à eux que tox_adopt reconnaît une session TOXIC. La 1.0 rangeait
 * une composition dans le preset de la piste 3 (0 à 7) : cette valeur est ignorée, pour que la boucle et le son de ces sessions reviennent.
 * À l'allumage on retrouve donc l'algo, le preset, la boucle et le tempo. Les retouches du son (un potard bougé depuis le preset)
 * ne reviennent que si la boucle est celle d'un pattern enregistré (tox_pat_boot).
 *
 * DESSIN : l'écran est coupé en régions. Une région est d'abord dessinée « à blanc » : chaque trait est seulement ajouté à une somme de contrôle.
 * Si la somme n'a pas changé, rien n'est envoyé à l'écran (envoyer tout l'écran prend ~80 ms). Pas de liste à tenir de ce qui dépend de quoi. */

/* ================================================================ les listes (tox_list.h, écrit par proto/maquette/liste.py) */
typedef struct { const char *name; uint8_t p[3]; int8_t env; int16_t chain; int8_t sw; uint8_t to; int8_t tr; uint8_t loop, rev; } tox_own_t;
typedef struct { const char *name; int8_t env; int16_t chain; uint8_t loop, rev; } tox_common_t;
typedef struct {
    const char *name, *fam, *phrase, *text, *pots[3];
    uint8_t view;
    int8_t alg;
    uint8_t nat, own, nown, common;
    uint16_t gain;
} tox_algo_t;
#include "tox_list.h"

#define TOX_TRK_WORK 2u                                 /* muette : ses pas servent de place de travail (tox_edited_guess) */
#define TOX_TRK_DRUM 3u                                 /* muette, moteur DRUM */

/* un preset, retrouvé dans les listes */
typedef struct {
    const char *name;
    int8_t alg, wave, env, sw, tr;                      /* wave : onde mise à la place (communs de FM et BITMASK), -1 = non */
    int16_t pidx;                                       /* le preset TOXIC (filtre, drive, MOD, enveloppe), -1 = l'algo nu */
    uint8_t nat, common, p[3], to, loop, rev;
} tox_pr_t;
static const uint8_t TOX_ENVS[5][4] = {{0, 42, 60, 22}, {8, 60, 127, 45}, {60, 60, 127, 90}, {3, 70, 110, 45}, {0, 74, 40, 60}};
/* les 4 ondes d'origine : leurs ondes (bit = SFX_*), la boucle de démonstration, l'onde et les potards des presets communs */
static const struct { uint8_t waves, loop, wave, p[2]; } TOX_NAT[5] = {
    {0, 0, 0, {0, 0}}, {1u << SFX_SAW | 1u << SFX_SQR, 0, 0, {0, 0}}, {1u << SFX_FM, 1, SFX_FM, {51, 78}},
    {1u << SFX_NOISE, 2, 0, {0, 0}}, {1u << SFX_MASK, 1, SFX_MASK, {68, 30}}};

static uint32_t tox_bits(uint32_t v) { uint32_t n = 0; for (; v; v &= v - 1u) n++; return n; }
/* les presets TOXIC de l'algo d'origine ti : combien, ou le numéro du k-ième */
static int32_t tox_nat(uint32_t nat, int32_t k)
{
    int32_t i, n = 0;
    for (i = 0; i < (int32_t)NELEM(SFX_PATCHES); i++)   /* (les presets d'algo, à la fin, ont l'onde ALGO : jamais comptés) */
        if ((TOX_NAT[nat].waves >> SFX_PATCHES[i].wave) & 1u) {
            if (n == k)
                return i;
            n++;
        }
    return n;
}
static int32_t tox_count(uint32_t a)                    /* combien de presets a l'algo a */
{
    const tox_algo_t *al = &TOX_ALGOS[a];
    return (al->nat ? tox_nat(al->nat, -1) : al->nown) + (int32_t)tox_bits(al->common);
}
/* le preset tp de l'algo ti ; la même règle que build() de liste.py */
static void tox_find(uint32_t ti, int32_t tp, tox_pr_t *r)
{
    const tox_algo_t *al = &TOX_ALGOS[ti];
    int32_t own = al->nat ? tox_nat(al->nat, -1) : al->nown, k;
    memset(r, 0, sizeof *r);
    r->alg = al->alg;
    r->nat = al->nat;
    r->wave = r->env = r->sw = -1;
    if (tp < own && al->nat) {                          /* un des 193 presets TOXIC */
        r->pidx = (int16_t)tox_nat(al->nat, tp);
        r->name = SFX_PRESETS[r->pidx].name;
        r->loop = TOX_NAT[al->nat].loop == 1u ? 4u : TOX_NAT[al->nat].loop;
        r->rev = 20;
    } else if (tp < own) {
        const tox_own_t *o = &TOX_OWN[al->own + tp];
        r->name = o->name;
        r->pidx = o->chain;
        r->env = o->env;
        r->sw = o->sw;
        r->to = o->to;
        r->tr = o->tr;
        r->loop = o->loop;
        r->rev = o->rev;
        memcpy(r->p, o->p, sizeof r->p);
    } else {                                            /* un preset commun : le (tp - own)-ième bit de al->common */
        const tox_common_t *c;
        for (k = 0, tp -= own; k < 7 && !(((al->common >> k) & 1u) && !tp--); k++)
            ;
        c = &TOX_COMMON[k];
        r->common = 1;
        r->name = c->name;
        r->pidx = c->chain;
        r->env = c->env;
        r->loop = c->loop;
        r->rev = c->rev;
        if (al->nat) {
            r->env = -1;
            r->wave = (int8_t)TOX_NAT[al->nat].wave;
            r->p[0] = TOX_NAT[al->nat].p[0];
            r->p[1] = TOX_NAT[al->nat].p[1];
        } else {                                        /* les potards du 1er preset propre, à mi-course du balayage */
            const tox_own_t *o = &TOX_OWN[al->own];
            memcpy(r->p, o->p, sizeof r->p);
            if (o->sw >= 0) {
                k = o->p[o->sw] + o->to;
                r->p[o->sw] = (uint8_t)((k >> 1) + (k & (k >> 1) & 1));   /* arrondi au pair, comme Python */
            }
        }
    }
}

/* ================================================================ l'état */
enum { PG_HOME, PG_ALGO, PG_MOD, PG_MIX, PG_FILT, PG_ENV, PG_LFO, PG_FX, PG_SLICE, PG_PRST, PG_ARP, PG_STEP, PG_SEQ, PG_PATT, PG_N };
enum { POP_NONE, POP_ALGO, POP_PRESET, POP_MSG, POP_CLEAR, POP_INFO, POP_SAVE, POP_UNSAVED };
static struct {
    uint8_t ti, page, foc;                              /* l'algo, la page, le réglage choisi */
    int16_t tp;                                         /* le preset */
    uint8_t pop, oti, edited;                           /* pop-up ; algo d'avant le geste ALGORITHM ; la boucle est à l'utilisateur */
    int16_t otp;
    uint32_t pop_t, pop_ms;
    char msg[24];
    int32_t slide;                                      /* la ligne des presets défile (Q8, -256 .. 256) */
    uint32_t used;                                      /* boutons qui ont servi à un geste : leur relâchement ne fait rien (bit = B_*) */
    uint32_t chord, chord_at;                           /* REC à l'arrêt : les touches tenues de l'accord en cours, et son pas */
    uint32_t clr_t, home_t, rec_t;                      /* l'effacement, HOME et REC seul tenus depuis (0 = non) */
    uint32_t clr_ms;                                    /* durée à tenir pour effacer : REC + PLAY 1 s, REC seul 2 s, un pattern 3 s */
    uint32_t kb_seen;
    int16_t ldep, ldst, crush, cur;                     /* LFO DEPTH et DEST, CRUSH, le pas choisi */
    uint32_t enc_ms[4];
    uint8_t pcur, psel, punsv, pkey;                    /* patterns : en cours, choisi, refusé car PAS SAUVE, par une touche (tox_patt.c) */
    uint8_t clr_pat;                                    /* REC tenu efface ce pattern (son numéro + 1), pas les notes de la boucle (0) */
    uint32_t save_t;                                    /* SAVE tenu depuis (0 = non) */
    uint32_t now, dt;
} S;
static sfx_patch_t tox_pa;                              /* la copie de travail du patch de la piste 1 */
static tox_pr_t tox_pr;                                 /* le preset en cours */
#define TT (&trk[0])

/* ================================================================ les réglages */
enum {
    X_A, X_B, X_C, X_PITCH, X_SCOOP, X_MTYPE, X_MAMT, X_MSPEED, X_MSHAPE, X_MDELAY, X_OSC, X_NOISE, X_RING, X_ROUGH,
    X_CUT, X_RESO, X_FENV, X_FDEC, X_FTYPE, X_ACC, X_VAR, X_ATK, X_DEC, X_SUS, X_REL, X_LRATE, X_LDEPTH, X_LDEST, X_LWAVE,
    X_DRIVE, X_CRUSH, X_DELAY, X_REVERB, X_SLMODE, X_SLPAT, X_SLRATE, X_SLDEPTH, X_VOLUME, X_VMODE, X_SPREAD, X_TAG,
    X_BPM, X_LEN, X_SWING, X_GATE, X_CLOCK, X_AMODE, X_ARATE, X_AOCT, X_AGATE, X_STEP, X_SNOTE, X_SLONG, X_SFLAG,
    X_PATT, X_PSON, X_PTEMPO, X_PDEP, X_N
};
enum { F_NUM, F_SGN, F_PC, F_REL, F_VPOLY, F_LENS, F_STEPN, F_NOTES };   /* comment une valeur s'écrit */
/* DEST : les 3 premiers et VOLUME passent par les routages de Felucca, les autres par tox_play.c. A B C s'écrivent avec le nom du potard de l'algo */
enum { LD_PITCH, LD_FILT, LD_PAN, LD_VOL, LD_A, LD_B, LD_C, LD_SET };     /* à partir de LD_SET : TLD_X */
static const char *const N_TLDEST[] = {"PITCH", "FILT", "PAN", "VOL.", "A", "B", "C", "F.RESO", "F.ENV", "F.DEC", "ROUGH", "MOD",
                                       "ATTACK", "DECAY", "SUST.", "REL.", "DELAY", "REV."};
static const uint8_t TLD_X[] = {X_RESO, X_FENV, X_FDEC, X_ROUGH, X_MAMT, X_ATK, X_DEC, X_SUS, X_REL, X_DELAY, X_REVERB};
_Static_assert(NELEM(N_TLDEST) == LD_SET + NELEM(TLD_X), "DEST : un nom par destination");
static const char *const N_TVMODE[] = {"MONO", "POLY"};
static const char *const N_TARATE[] = {"1/4", "1/8", "1/16", "1/32", "8T", "16T"};
static const char *const N_TGARDE[] = {"GARDE", "CHANGE"};
static const char *const N_TDEP[] = {"FIN", "DIRECT"};
static const char *const N_TFLAG[] = {"NONE", "ACC", "SLD", "A+S"};
#define TV_PATCH(f) (0x100u + offsetof(sfx_patch_t, f))     /* un octet du patch */
#define TV_SPEC 0xFFFFu                                     /* calculé dans tox_get / tox_set */
#define NM(n) n, 0, NELEM(n) - 1
static const struct { const char *label, *const *names; int16_t lo, hi; uint16_t at; uint8_t fmt; } TX[X_N] = {
    [X_A] = {"A", 0, 0, 127, TV_SPEC, 0}, [X_B] = {"B", 0, 0, 127, TV_SPEC, 0}, [X_C] = {"C", 0, 0, 127, TV_SPEC, 0},
    [X_PITCH] = {"PITCH", 0, -24, 24, TV_SPEC, F_SGN}, [X_SCOOP] = {"SCOOP", 0, 0, 127, P_E4, 0},
    [X_MTYPE] = {"TYPE", NM(N_SFX_MOD), TV_PATCH(mod_type), 0}, [X_MAMT] = {"AMOUNT", 0, 0, 127, P_E6, 0},
    [X_MSPEED] = {"SPEED", 0, 0, 127, P_E7, 0}, [X_MSHAPE] = {"SHAPE", 0, 0, 127, TV_PATCH(mod_shape), 0},
    [X_MDELAY] = {"DELAY", 0, 0, 127, TV_PATCH(mod_delay), F_REL},
    [X_OSC] = {"OSC", 0, 0, 127, TV_PATCH(osc), 0}, [X_NOISE] = {"NOISE", 0, 0, 127, TV_PATCH(noise), 0},
    [X_RING] = {"RING", 0, 0, 127, TV_PATCH(ring), 0}, [X_ROUGH] = {"ROUGH", 0, 0, 127, P_E5, 0},
    [X_CUT] = {"CUTOFF", 0, 0, 127, P_E0, 0}, [X_RESO] = {"RESO", 0, 0, 127, P_E1, 0}, [X_FENV] = {"ENV", 0, 0, 127, P_E2, 0},
    [X_FDEC] = {"DECAY", 0, 0, 127, P_E3, 0}, [X_FTYPE] = {"TYPE", NM(N_SFX_FILT), TV_PATCH(ftype), 0},
    [X_ACC] = {"ACCNT", 0, 0, 127, TV_PATCH(accent), 0}, [X_VAR] = {"ALGO", NM(N_SFX_ALGO), TV_PATCH(algo), 0},
    [X_ATK] = {"ATTACK", 0, 0, 127, P_ATK, 0}, [X_DEC] = {"DECAY", 0, 0, 127, P_DEC, 0},
    [X_SUS] = {"SUST.", 0, 0, 127, P_SUS, 0}, [X_REL] = {"REL.", 0, 0, 127, P_REL, 0},
    [X_LRATE] = {"RATE", 0, 0, 127, P_LRATE, 0}, [X_LDEPTH] = {"DEPTH", 0, 0, 127, TV_SPEC, 0},
    [X_LDEST] = {"DEST", NM(N_TLDEST), TV_SPEC, 0}, [X_LWAVE] = {"WAVE", NM(N_LWAVE), P_LWAVE, 0},
    [X_DRIVE] = {"DRIVE", 0, 0, 127, TV_PATCH(drive), 0}, [X_CRUSH] = {"CRUSH", 0, 0, 127, TV_SPEC, 0},
    [X_DELAY] = {"DELAY", 0, 0, 127, P_DLY, 0}, [X_REVERB] = {"REVERB", 0, 0, 127, P_REV, 0},
    [X_SLMODE] = {"MODE", NM(N_SLCR), P_SLCR, 0}, [X_SLPAT] = {"PAT", 0, 1, 16, P_SLPAT, 0},
    [X_SLRATE] = {"RATE", NM(N_SLDIV), P_SLRATE, 0}, [X_SLDEPTH] = {"DEPTH", 0, 0, 100, TV_SPEC, F_PC},
    [X_VOLUME] = {"VOLUME", 0, 0, 127, P_LEVEL, 0}, [X_VMODE] = {"MODE", NM(N_TVMODE), TV_SPEC, 0},
    [X_SPREAD] = {"SPREAD", 0, 0, 127, P_SPRD, 0}, [X_TAG] = {"TAG", NM(N_SFX_TAG), TV_PATCH(tag), 0},
    [X_BPM] = {"BPM", 0, 40, 240, TV_SPEC, 0}, [X_LEN] = {"LEN", 0, 0, 3, TV_SPEC, F_LENS}, [X_SWING] = {"SWING", 0, 0, 100, P_SSWING, F_PC},
    [X_GATE] = {"GATE", 0, 5, 99, TV_SPEC, F_PC},
    [X_CLOCK] = {"CLOCK", NM(N_CLOCK), TV_SPEC, 0},     /* INT, USB, TRS : params.c */
    [X_AMODE] = {"MODE", NM(N_AMODE), P_AMODE, 0}, [X_ARATE] = {"RATE", NM(N_TARATE), P_ARATE, 0},
    [X_AOCT] = {"OCT", 0, 1, 4, P_AOCT, 0}, [X_AGATE] = {"GATE", 0, 5, 99, TV_SPEC, F_PC},
    [X_STEP] = {"STEP", 0, 0, NSTEP - 1, TV_SPEC, F_STEPN}, [X_SNOTE] = {"NOTE", 0, -1, 127, TV_SPEC, F_NOTES},
    [X_SLONG] = {"LONG", 0, 1, 32, TV_SPEC, 0}, [X_SFLAG] = {"FLAG", NM(N_TFLAG), TV_SPEC, 0},
    [X_PATT] = {"PATT", 0, 0, TOX_NPAT - 1, TV_SPEC, F_STEPN}, [X_PSON] = {"SON", NM(N_TGARDE), TV_SPEC, 0},
    [X_PTEMPO] = {"TEMPO", NM(N_TGARDE), TV_SPEC, 0}, [X_PDEP] = {"DEPART", NM(N_TDEP), TV_SPEC, 0},
};
#undef NM

/* les pages : 4 potards, puis les réglages de SELECT + ALGORITHM (X_N = rien) */
#define NOX {X_N, X_N, X_N}
static const struct { const char *tab; uint8_t grp, btn, k[4], x[3]; } TPG[PG_N] = {
    [PG_HOME] = {"", 0, B_HOME, {X_N, X_N, X_N, X_N}, NOX},
    [PG_ALGO] = {"ALGO", 0, B_SCL, {X_A, X_B, X_C, X_PITCH}, {X_SCOOP, X_N, X_N}},
    [PG_MOD] = {"MOD", 0, B_SCL, {X_MTYPE, X_MAMT, X_MSPEED, X_MSHAPE}, {X_MDELAY, X_N, X_N}},
    [PG_MIX] = {"MIX", 0, B_EDIT, {X_OSC, X_NOISE, X_RING, X_ROUGH}, NOX},
    [PG_FILT] = {"FILT", 0, B_EDIT, {X_CUT, X_RESO, X_FENV, X_FDEC}, {X_FTYPE, X_ACC, X_VAR}},
    [PG_ENV] = {"ENV", 0, B_ENV, {X_ATK, X_DEC, X_SUS, X_REL}, NOX},
    [PG_LFO] = {"LFO", 0, B_LFO, {X_LRATE, X_LDEPTH, X_LDEST, X_LWAVE}, NOX},
    [PG_FX] = {"FX", 0, B_FX, {X_DRIVE, X_CRUSH, X_DELAY, X_REVERB}, NOX},
    [PG_SLICE] = {"SLICE", 0, B_FX, {X_SLMODE, X_SLPAT, X_SLRATE, X_SLDEPTH}, NOX},
    [PG_PRST] = {"PRST", 0, B_GLO, {X_VOLUME, X_VMODE, X_SPREAD, X_TAG}, NOX},
    [PG_ARP] = {"ARP", 1, B_ARP, {X_AMODE, X_ARATE, X_AOCT, X_AGATE}, NOX},
    [PG_STEP] = {"STEP", 2, B_SEQ, {X_STEP, X_SNOTE, X_SLONG, X_SFLAG}, NOX},
    [PG_SEQ] = {"SEQ", 2, B_SEQ, {X_BPM, X_LEN, X_SWING, X_GATE}, {X_CLOCK, X_N, X_N}},
    [PG_PATT] = {"PATT", 2, B_SEQ, {X_PATT, X_PSON, X_PTEMPO, X_PDEP}, NOX},
};
static const uint8_t TGRP[3][8] = {{PG_ALGO, PG_MOD, PG_MIX, PG_FILT, PG_ENV, PG_LFO, PG_FX, PG_PRST}, {PG_ARP}, {PG_STEP, PG_SEQ, PG_PATT}};
static const uint8_t TGRP_N[3] = {8, 1, 3};
/* le k-ième réglage de la page (0..3 les potards, puis ceux de SELECT), X_N = il n'y en a pas */
static uint32_t tox_item(uint32_t pg, uint32_t k) { return k < 4u ? TPG[pg].k[k] : k < 7u ? TPG[pg].x[k - 4u] : X_N; }
static uint32_t tox_items(uint32_t pg) { uint32_t n = 4; while (n < 7u && TPG[pg].x[n - 4u] != X_N) n++; return n; }
static const char *tox_label(uint32_t id) { return id <= X_C ? TOX_ALGOS[S.ti].pots[id] : TX[id].label; }

/* ---------------------------------------------------------------- la boucle, vue comme la page STEP : une note et sa durée */
static uint32_t tox_len(void) { return (uint32_t)clamp(TT->p[P_SLEN], 1, NSTEP); }
static int tox_note_at(uint32_t i) { return TT->step[i].time == ST_NOTE && TT->step[i].n; }
static uint32_t tox_long(uint32_t i)                    /* une note et les pas TIE qui la suivent */
{
    uint32_t n = 1;
    if (!tox_note_at(i))
        return 1;
    while (i + n < NSTEP && n < 32u && TT->step[i + n].time == ST_TIE)
        n++;
    return n;
}
/* la durée de la note du pas i ; elle s'arrête à la note suivante : allonger n'efface rien */
static void tox_set_long(uint32_t i, uint32_t len)
{
    uint32_t k, was = tox_long(i);
    if (!tox_note_at(i))
        return;
    fm1_irq_off();
    for (k = 1; k < was; k++)
        step_clear(&TT->step[i + k]);
    for (k = 1; k < len && i + k < tox_len() && !tox_note_at(i + k); k++) {
        step_clear(&TT->step[i + k]);
        TT->step[i + k].time = ST_TIE;
    }
    fm1_irq_on();
}
/* la note la plus grave (hi : la plus aiguë) du pas i ; REC en jouant ne range pas les notes d'un accord dans l'ordre */
static int32_t tox_note_end(uint32_t i, int hi)
{
    const step_t *s = &TT->step[i];
    int32_t k, r = s->note[0];
    for (k = 1; k < s->n && k < 4; k++)
        if (hi ? s->note[k] > r : s->note[k] < r)
            r = s->note[k];
    return r;
}
static void tox_set_note(uint32_t i, int32_t note)      /* la note la plus grave ; un accord bouge d'un bloc. -1 = vide */
{
    step_t *s = &TT->step[i];
    uint32_t k;
    fm1_irq_off();
    if (note < 0) {
        uint32_t was = tox_long(i);
        for (k = 0; k < was; k++)
            step_clear(s + k);
    } else {
        if (!tox_note_at(i)) {
            step_clear(s);
            s->time = ST_NOTE;
            s->n = 1;
            s->note[0] = (uint8_t)note;
        }
        note = clamp(note - tox_note_end(i, 0), -127, 127 - tox_note_end(i, 1));    /* de combien ; l'aiguë s'arrête à 127 */
        for (k = 0; k < s->n && k < 4u; k++)
            s->note[k] = (uint8_t)(s->note[k] + note);
    }
    fm1_irq_on();
}
/* une note de plus dans le pas i : 4 au plus, la 5e ne change rien */
static void tox_add_note(uint32_t i, int32_t note)
{
    step_t *s = &TT->step[i];
    uint32_t k;
    for (k = 0; k < s->n && s->note[k] != note; k++)
        ;
    if (k < s->n || k >= 4u)
        return;
    fm1_irq_off();
    s->note[k] = (uint8_t)note;
    s->n = (uint8_t)(k + 1u);
    fm1_irq_on();
}

/* les boucles de démonstration, tant que rien n'est enregistré : {pas, note, durée, drapeau (1 accent, 2 slide)} ; les mêmes que la maquette
 * (proto/maquette/machine.c) */
typedef struct { uint8_t s, n, l, f; } tox_ev_t;
static const tox_ev_t TL_RIFF[] = {{0, 60, 1, 0}, {1, 60, 1, 0}, {2, 72, 1, 1}, {3, 60, 1, 0}, {4, 63, 1, 0}, {5, 60, 1, 0}, {6, 75, 1, 1},
    {7, 60, 1, 0}, {8, 58, 1, 0}, {9, 60, 1, 0}, {10, 72, 1, 0}, {11, 67, 1, 0}, {12, 60, 1, 0}, {13, 84, 1, 1}, {14, 60, 1, 0}, {15, 63, 1, 0},
    {16, 60, 1, 0}, {17, 60, 1, 0}, {18, 72, 1, 1}, {19, 60, 1, 0}, {20, 63, 1, 0}, {21, 60, 1, 0}, {22, 75, 1, 1}, {23, 60, 1, 0}, {24, 58, 1, 0},
    {25, 60, 1, 0}, {26, 72, 1, 0}, {27, 67, 1, 0}, {28, 60, 1, 0}, {29, 84, 1, 1}, {30, 87, 1, 0}, {31, 63, 1, 0}};
static const tox_ev_t TL_COUPS[] = {{2, 72, 1, 0}, {5, 79, 1, 0}, {6, 84, 1, 1}, {10, 72, 2, 0}, {13, 86, 1, 1}, {14, 79, 1, 0}, {18, 74, 1, 0},
    {21, 91, 1, 0}, {22, 84, 1, 1}, {26, 77, 3, 1}, {30, 96, 1, 0}, {31, 89, 1, 0}};
static const tox_ev_t TL_TENU[] = {{0, 60, 15, 0}, {16, 55, 15, 0}};
static const tox_ev_t TL_DRONE[] = {{0, 36, 32, 0}};
static const tox_ev_t TL_MELO[] = {{0, 60, 4, 0}, {4, 63, 4, 0}, {8, 67, 4, 0}, {12, 72, 4, 1}, {16, 70, 7, 0}, {24, 58, 7, 0}};
static const tox_ev_t TL_NAPPE[] = {{0, 36, 32, 0}, {32, 37, 16, 0}, {48, 32, 16, 0}};
static const tox_ev_t TL_BASSE[] = {{0, 48, 6, 1}, {6, 48, 2, 0}, {8, 49, 4, 0}, {12, 48, 4, 0}, {16, 44, 6, 1}, {22, 44, 2, 0}, {24, 53, 2, 0},
    {26, 49, 2, 0}, {28, 48, 4, 0}};
static const tox_ev_t TL_PERCU[] = {{0, 48, 1, 1}, {3, 60, 1, 0}, {6, 55, 1, 0}, {9, 48, 1, 0}, {12, 63, 1, 0}, {14, 60, 1, 0}, {16, 48, 1, 1},
    {18, 55, 1, 0}, {21, 67, 1, 0}, {24, 60, 1, 0}, {25, 60, 1, 0}, {27, 48, 1, 0}, {29, 72, 1, 0}, {31, 55, 1, 0}};
#define TL(k, a, l) [k] = {a, NELEM(a), l}
static const struct { const tox_ev_t *e; uint8_t n, len; } TOX_LOOPS[13] = {
    TL(0, TL_RIFF, 32), TL(1, TL_COUPS, 32), TL(2, TL_TENU, 32), TL(3, TL_DRONE, 32), TL(4, TL_MELO, 32), TL(10, TL_NAPPE, 64),
    TL(11, TL_BASSE, 32), TL(12, TL_PERCU, 32)};
#undef TL
static void tox_demo_write(step_t *st, uint32_t loop)
{
    uint32_t i, k;
    if (loop >= NELEM(TOX_LOOPS) || !TOX_LOOPS[loop].e)
        loop = 0;
    for (i = 0; i < NSTEP; i++)
        step_clear(&st[i]);
    for (i = 0; i < TOX_LOOPS[loop].n; i++) {
        const tox_ev_t *e = &TOX_LOOPS[loop].e[i];
        step_t *s = &st[e->s];
        s->time = ST_NOTE;
        s->n = 1;
        s->note[0] = e->n;
        s->flags = e->f;                                /* (1 = SF_ACCENT, 2 = SF_SLIDE) */
        for (k = 1; k < e->l && e->s + k < NSTEP; k++)
            s[k].time = ST_TIE;
    }
}
static void tox_demo(uint32_t loop)
{
    if (S.edited)
        return;
    fm1_irq_off();
    tox_demo_write(TT->step, loop);
    TT->p[P_SLEN] = loop < NELEM(TOX_LOOPS) && TOX_LOOPS[loop].e ? TOX_LOOPS[loop].len : 32;
    fm1_irq_on();
}

/* ---------------------------------------------------------------- lire et écrire un réglage */
static int32_t tox_pitch_byte(int32_t s) { return s > 0 ? 64 + (s * 63 + 23) / 24 : 64 - (-s * 63 + 23) / 24; }  /* tronqué par le moteur */
/* A B C : ceux de l'algo, ou ceux du moteur pour les 4 ondes d'origine (-1 l'algo, -2 RATIO ou MASK, -3 INDEX ou SCAN) */
static int32_t tox_abc_of(uint32_t n, uint32_t k)
{
    static const int8_t nat[5][3] = {{-1, -1, -1}, {X_CUT, X_RESO, X_DRIVE}, {-2, -3, X_RING}, {X_CUT, X_RESO, X_DRIVE}, {-2, -3, X_NOISE}};
    return nat[n][k];
}
static int32_t tox_abc(uint32_t k) { return tox_abc_of(tox_pr.nat, k); }
static void tox_patch(void) { sfx_patch_write(0, &tox_pa); }

static int32_t tox_get(uint32_t id)
{
    const step_t *s = &TT->step[S.cur & (NSTEP - 1)];
    uint32_t at = TX[id].at;
    if (id <= X_C) {
        int32_t r = tox_abc(id);
        if (r >= 0)
            return tox_get((uint32_t)r);
        if (r == -2)
            return tox_pr.nat == 2u ? tox_pa.ratio * 8 + 3 : tox_pa.ratio * 4 + 1;
        if (r == -3)
            return tox_pa.index;
        return ((const sfx_part_t *)ENG_MEM(0))->ap_ok && TT->engine == ENGI_TOXIC && tox_pa.mv == id + 1u ?
               clamp(((const sfx_part_t *)ENG_MEM(0))->ap[id] >> 8, 0, 127) : (&tox_pa.a)[id];   /* un potard balayé : on le voit bouger */
    }
    if (at < 0x100u)
        return TT->p[at];
    if (at != TV_SPEC)
        return ((const uint8_t *)&tox_pa)[at - 0x100u];
    switch (id) {
    case X_PITCH: return ((int32_t)tox_pa.pitch - 64) * 24 / 63;
    case X_LDEPTH: return S.ldep;
    case X_LDEST: return S.ldst;
    case X_CRUSH: return S.crush;
    case X_SLDEPTH: return (TT->p[P_SLDEPTH] * 100 + 63) / 127;
    case X_VMODE: return TT->p[P_VOICE] == V_POLY;
    case X_BPM: return song.g[G_BPM];
    case X_CLOCK: return song.g[G_CLOCK];
    case X_LEN: return TT->p[P_SLEN] > 32 ? 3 : TT->p[P_SLEN] > 16 ? 2 : TT->p[P_SLEN] > 8;
    case X_GATE: return (TT->p[P_SGATE] * 100 + 64) / 128;
    case X_AGATE: return (TT->p[P_AGATE] * 100 + 64) / 128;
    case X_STEP: return S.cur;
    case X_SNOTE: return tox_note_at((uint32_t)S.cur) ? tox_note_end((uint32_t)S.cur, 0) : -1;
    case X_SLONG: return (int32_t)tox_long((uint32_t)S.cur);
    case X_SFLAG: return s->flags & (SF_ACCENT | SF_SLIDE);
    case X_PATT: return S.psel;
    case X_PSON: return tox_nx.snd;
    case X_PTEMPO: return tox_nx.bpm_on;
    case X_PDEP: return tox_nx.now;
    default: return 0;
    }
}
/* LFO : DEPTH et DEST -> les routages de Felucca. PITCH à fond = +-12 demi-tons, FILT à fond = +-3/4 de la course du filtre (comme la maquette),
 * PAN à fond = tout à gauche .. tout à droite (matrice, 1re case), VOLUME à fond = du silence au plein niveau. Les autres : tox_play.c */
static void tox_lfo_calc(int32_t dep, int32_t dst, uint32_t nat, tox_lv_t *o)
{
    uint32_t at = TOX_LNONE;
    int32_t hi = 127;
    if (dst >= LD_A) {
        int32_t id = dst < LD_SET ? tox_abc_of(nat, (uint32_t)(dst - LD_A)) : TLD_X[dst - LD_SET];
        if (id == -1)
            at = TV_PATCH(a) + (uint32_t)(dst - LD_A);
        else if (id == -2) {                            /* RATIO : 16 rapports ; MASK : 32 masques */
            at = TV_PATCH(ratio);
            hi = nat == 2u ? 15 : 31;
        } else
            at = id == -3 ? TV_PATCH(index) : TX[id].at;
    }
    o->pit = (int16_t)(dst == LD_PITCH ? dep / 2 : 0);
    o->amp = (int16_t)(dst == LD_VOL ? dep : 0);
    o->shp = (int16_t)(dst == LD_FILT ? dep * 48 / 127 : 0);
    o->pan = (int16_t)(dst == LD_PAN ? dep / 4 : 0);    /* (64 = toute la plage, 128 : la moitié de part et d'autre du centre) */
    o->lat = (uint16_t)at;
    o->lhi = (uint8_t)hi;
    o->ldep = (uint8_t)dep;
}
static void tox_lfo_apply(void)
{
    tox_lv_t o;
    tox_lfo_calc(S.ldep, S.ldst, tox_pr.nat, &o);
    fm1_irq_off();
    tox_lfo_put(&o);
    fm1_irq_on();
}
/* CRUSH : l'INSERT de Felucca, moins de bits et un échantillon tenu (la courbe de la maquette : 11 bits de moins, 1 échantillon sur 16) */
static void tox_crush_calc(int32_t c, int16_t *ins)
{
    int32_t hold = 1 + c * c / 1100, k = 15;
    while (k > 0 && INS_HOLD[k] < hold)
        k--;
    ins[0] = (int16_t)(127 - c / 11 * 8);
    ins[1] = (int16_t)(k * 8 + 7);
    ins[2] = (int16_t)(c ? IT_CRUSH : IT_OFF);
}
static void tox_crush_apply(void)
{
    int16_t ins[3];
    tox_crush_calc(S.crush, ins);
    fm1_irq_off();
    tox_crush_put(ins);
    fm1_irq_on();
}
static void tox_set(uint32_t id, int32_t v)
{
    uint32_t at = TX[id].at, i = (uint32_t)S.cur & (NSTEP - 1u);
    v = clamp(v, TX[id].lo, TX[id].hi);
    if (id <= X_C) {
        int32_t r = tox_abc(id);
        if (r >= 0) {
            tox_set((uint32_t)r, v);
            return;
        }
        if (r == -2)
            tox_pa.ratio = (uint8_t)(tox_pr.nat == 2u ? v / 8 : v / 4);
        else if (r == -3)
            tox_pa.index = (uint8_t)v;
        else {
            if (tox_pa.mv == id + 1u)                   /* on touche le potard qui bougeait : il est à toi */
                tox_pa.mv = 0;
            (&tox_pa.a)[id] = (uint8_t)v;
        }
        tox_patch();
        return;
    }
    if (at < 0x100u) {
        TT->p[at] = (int16_t)v;
        return;
    }
    if (at != TV_SPEC) {
        ((uint8_t *)&tox_pa)[at - 0x100u] = (uint8_t)v;
        tox_patch();
        return;
    }
    switch (id) {
    case X_PITCH:
        tox_pa.pitch = (uint8_t)clamp(tox_pitch_byte(v), 0, 127);
        tox_patch();
        break;
    case X_LDEPTH: S.ldep = (int16_t)v; tox_lfo_apply(); break;
    case X_LDEST: S.ldst = (int16_t)v; tox_lfo_apply(); break;
    case X_CRUSH: S.crush = (int16_t)v; tox_crush_apply(); break;
    case X_SLDEPTH: TT->p[P_SLDEPTH] = (int16_t)((v * 127 + 50) / 100); break;
    case X_VMODE:
        panic_req |= 1u;
        TT->p[P_VOICE] = (int16_t)(v ? V_POLY : V_MONO);
        break;
    case X_BPM:
        if (!song.g[G_CLOCK])                           /* (horloge externe : c'est elle qui donne le tempo) */
            song.g[G_BPM] = (int16_t)v;
        break;
    case X_CLOCK: song.g[G_CLOCK] = (int16_t)v; break;  /* (events_block arrête la lecture et repart de zéro) */
    case X_LEN: TT->p[P_SLEN] = (int16_t)(8 << v); break;
    case X_GATE: TT->p[P_SGATE] = (int16_t)((v * 128 + 50) / 100); break;
    case X_AGATE: TT->p[P_AGATE] = (int16_t)((v * 128 + 50) / 100); break;
    case X_STEP: S.cur = (int16_t)v; break;
    case X_SNOTE: tox_set_note(i, v); S.edited = 1; break;
    case X_SLONG: tox_set_long(i, (uint32_t)v); S.edited = 1; break;
    case X_SFLAG:
        if (tox_note_at(i))
            TT->step[i].flags = (uint8_t)((TT->step[i].flags & ~(SF_ACCENT | SF_SLIDE)) | (uint32_t)v);
        S.edited = 1;
        break;
    case X_PATT: S.psel = (uint8_t)v; break;
    case X_PSON: tox_nx.snd = (uint8_t)v; break;
    case X_PTEMPO: tox_nx.bpm_on = (uint8_t)v; break;
    case X_PDEP: tox_nx.now = (uint8_t)v; break;
    default: break;
    }
}

/* ================================================================ charger un preset */
/* tout le son d'un coup ; ni la boucle de l'utilisateur, ni l'arpège ne bougent */
static void tox_load(void)
{
    static const sfx_patch_t nu = SFX_PATCH(SFX_ALGO, 64, 64, 0, 0, SFX_MOD_OFF, 64, 127, 0, 0, SFX_OFF, 64, SFX_ACID, 0, SFX_TAG_NONE);
    static const int8_t nu_e[8] = {127, 0, 0, 64, 0, 0, 0, 64};
    const tox_pr_t *r = &tox_pr;
    const uint8_t *e;
    uint32_t k;
    S.tp = (int16_t)clamp(S.tp, 0, tox_count(S.ti) - 1);
    tox_find(S.ti, S.tp, &tox_pr);
    e = r->env >= 0 ? TOX_ENVS[r->env] : SFX_PRESETS[r->pidx].env;
    tox_pa = r->pidx >= 0 ? SFX_PATCHES[r->pidx] : nu;
    if (r->alg >= 0) {
        tox_pa.wave = SFX_ALGO;
        tox_pa.alg = (uint8_t)r->alg;
        tox_pa.a = r->p[0];
        tox_pa.b = r->p[1];
        tox_pa.c = r->p[2];
        tox_pa.mv = (uint8_t)(r->sw + 1);
        tox_pa.mv_to = r->to;
    } else if (r->wave >= 0) {
        tox_pa.wave = (uint8_t)r->wave;
        tox_pa.ratio = (uint8_t)(r->nat == 2u ? r->p[0] / 8u : r->p[0] / 4u);
        tox_pa.index = r->p[1];
    }
    if (r->tr)
        tox_pa.pitch = (uint8_t)tox_pitch_byte(r->tr);
    fm1_irq_off();                                      /* le rendu ne doit pas voir la moitié d'un son */
    panic_req |= 1u;
    for (k = 0; k < 8u; k++)
        TT->p[P_E0 + k] = r->pidx >= 0 ? SFX_PRESETS[r->pidx].e[k] : nu_e[k];
    TT->p[P_ATK] = e[0];
    TT->p[P_DEC] = e[1];
    TT->p[P_SUS] = e[2];
    TT->p[P_REL] = e[3];
    TT->p[P_REV] = r->rev;
    TT->p[P_DLY] = 0;
    TT->p[P_SLCR] = 0;
    tox.gain = TOX_GAIN[TOX_ALGOS[S.ti].gain + (uint32_t)S.tp];
    TT->preset = (uint8_t)S.tp;                         /* (en tête du fichier : ce que l'autosave retient) */
    trk[1].preset = S.ti;
    tox_patch();
    fm1_irq_on();
    S.ldep = S.crush = 0;
    tox_lfo_apply();
    tox_crush_apply();
    tox_demo(r->loop);
}

/* les 4 pistes et les réglages généraux que l'interface ne montre pas, toujours les mêmes */
static void tox_tracks(void)
{
    uint32_t i;
    int16_t *p;
    undo_depth++;                                       /* (SAVE tenu, UNDO : à Felucca, pas ici) */
    for (i = 0; i < NTRK; i++)
        if (trk[i].eng_req != (i == TOX_TRK_DRUM ? ENGI_DRUM : ENGI_TOXIC))
            set_engine_of(&trk[i], i == TOX_TRK_DRUM ? ENGI_DRUM : ENGI_TOXIC);
    undo_depth--;
    song.sel = 0;                                       /* les touches jouent la piste 1 */
    p = TT->p;
    p[P_MUTE] = p[P_PAN] = 0;
    p[P_QUANT] = QN_SEQT;                               /* la boucle suit TRANSPOSE ; gamme chromatique : aucune note n'est déplacée */
    p[P_SCALE] = p[P_ROOT] = 0;
    p[P_LTRIG] = 1;                                     /* le LFO tourne librement */
    p[P_SDIV] = 2;                                      /* un pas = une double croche */
    p[P_DIST] = p[P_CHOR] = p[P_AHOLD] = p[P_GLIDE] = 0;
    for (i = 1; i < NTRK; i++)
        trk[i].p[P_MUTE] = 1;                           /* seule la piste 1 joue */
    song.g[G_DTIME] = 10;                               /* l'écho : 3 doubles croches (1/8D), peu de retours */
    song.g[G_DFDBK] = 35;
    song.g[G_SWING] = 0;                                /* (le swing est celui de la piste) */
}
/* une boucle vide au rallumage : la démonstration revient ; sinon elle est à l'utilisateur, sauf si c'est exactement la démonstration */
static void tox_edited_guess(void)
{
    step_t *w = trk[TOX_TRK_WORK].step;                 /* (piste muette : une place de travail) */
    tox_pr_t r;
    uint32_t i, any = 0;
    tox_find(S.ti, clamp(S.tp, 0, tox_count(S.ti) - 1), &r);
    tox_demo_write(w, r.loop);
    for (i = 0; i < NSTEP; i++)
        any |= TT->step[i].time == ST_NOTE && TT->step[i].n;
    S.edited = any && memcmp(w, TT->step, sizeof TT->step) != 0;
    for (i = 0; i < NSTEP; i++)
        step_clear(&w[i]);
}
/* l'allumage (après autosave_boot) et un projet chargé par l'éditeur : reprendre ce que les pistes disent, ou partir de LOGIC, 4 OPS */
static void tox_adopt(void)
{
    uint32_t i, ok;
    tox_nx.next = tox_nx.done = 0;                      /* (un pattern qui attendait était pour l'ancienne session) */
    ok = trk[TOX_TRK_DRUM].eng_req == ENGI_DRUM && trk[1].preset < TOX_N && trk[TOX_TRK_WORK].p[P_MUTE];
    for (i = 0; i < 3u; i++)
        ok = ok && trk[i].eng_req == ENGI_TOXIC;
    if (ok) {
        S.ti = trk[1].preset;
        S.tp = trk[0].preset;
        tox_edited_guess();
    } else {                                            /* rien, ou une session de Felucca */
        undo_depth++;
        for (i = 0; i < NTRK; i++)
            track_defaults(&trk[i]);
        undo_depth--;
        tox_tracks();                                   /* (d'abord les moteurs : leur 1er preset efface ce qui suit) */
        TT->p[P_LEVEL] = 100;
        TT->p[P_SPRD] = 40;
        TT->p[P_SGATE] = 90;                            /* 70 % */
        TT->p[P_AGATE] = 77;                            /* 60 % */
        TT->p[P_ARATE] = 2;
        TT->p[P_SLRATE] = 2;
        TT->p[P_LRATE] = 50;
        song.g[G_BPM] = 140;
        S.ti = 4;
        S.tp = 0;
        S.edited = 0;
    }
    tox_tracks();
    tox_load();
}
static void tox_pat_boot(void);                         /* tox_patt.c */
static void tox_boot(void)
{
    tox_adopt();
    tox_pat_boot();
    tox.tap = 1;
    ui.msg_t = 0;                                       /* (« RESTORED » : inutile, on le voit) */
}
/* l'éditeur ou un projet a changé les pistes sous nos pieds */
static void tox_sync(void)
{
    uint32_t i, bad = 0;
    for (i = 0; i < NTRK; i++)
        bad |= trk[i].eng_req != (i == TOX_TRK_DRUM ? ENGI_DRUM : ENGI_TOXIC);
    if (bad || TT->preset != (uint8_t)S.tp || trk[1].preset != S.ti)
        tox_adopt();
}

/* ================================================================ les gestes */
static void tox_pop(uint32_t kind, uint32_t ms)
{
    S.pop = (uint8_t)kind;
    S.pop_t = fm1_ms;
    S.pop_ms = ms;
}
static void tox_msg(const char *a, uint32_t ms)
{
    str_cpy(S.msg, a, sizeof S.msg);
    tox_pop(POP_MSG, ms);
}
static char *tox_dec(char *o, int32_t v, uint32_t sign)  /* un nombre ; sign : « + » devant un positif */
{
    char b[8];
    uint32_t n = 0, u = (uint32_t)(v < 0 ? -v : v);
    if (v < 0 || (sign && v > 0))
        *o++ = v < 0 ? '-' : '+';
    do b[n++] = (char)('0' + u % 10u); while ((u /= 10u) && n < 7u);
    while (n)
        *o++ = b[--n];
    *o = 0;
    return o;
}
static int32_t tox_find_name(uint32_t ti, const char *n) /* le preset commun de ce nom, 0 s'il n'y est pas */
{
    int32_t k, c = tox_count(ti);
    tox_pr_t r;
    for (k = 0; k < c; k++) {
        tox_find(ti, k, &r);
        if (r.common && str_eq(r.name, n))
            return k;
    }
    return 0;
}
/* l'algo à d crans de celui-ci, dans l'ordre du potard ; tox_rank : son rang. S.ti reste la place dans TOX_ALGOS, celle qu'on enregistre */
static int32_t tox_rank(uint32_t ti)
{
    int32_t r = 0;
    while (r < TOX_N - 1 && TOX_ORDER[r] != ti)
        r++;
    return r;
}
static uint8_t tox_next(int32_t d) { return TOX_ORDER[((tox_rank(S.ti) + d) % TOX_N + TOX_N) % TOX_N]; }
/* ALGORITHM sur l'accueil : un preset commun suit d'algo en algo, tant que dure le geste */
static void tox_algo(int32_t d)
{
    tox_pr_t o;
    if (S.pop != POP_ALGO) {
        S.oti = S.ti;
        S.otp = S.tp;
    }
    S.ti = tox_next(d);
    tox_find(S.oti, S.otp, &o);
    S.tp = (int16_t)(o.common ? tox_find_name(S.ti, o.name) : 0);
    tox_load();
    tox_pop(POP_ALGO, 2200);
}
static void tox_preset(int32_t d)
{
    int32_t n = tox_count(S.ti);
    S.tp = (int16_t)(((S.tp + d) % n + n) % n);
    tox_load();
    if (S.page == PG_HOME)
        S.slide = d > 0 ? 256 : -256;
    else
        tox_pop(POP_PRESET, 1000);
}
static void tox_go(uint32_t pg)
{
    if (pg == PG_PATT)
        S.psel = S.pcur;
    S.page = (uint8_t)pg;
    S.foc = 0;
    S.pop = POP_NONE;
}
static void tox_bump(uint32_t id, int32_t d)
{
    if (id == X_BPM && song.g[G_CLOCK]) {
        tox_msg(song.g[G_CLOCK] == 1 ? "HORLOGE USB" : "HORLOGE TRS", 1000);
        return;
    }
    /* RATIO de FM (16 rapports) et MASQUE de BITMASK (32) occupent toute la course du potard : un cran = une valeur. Avec d = 1, l'arrondi de
     * tox_set rendait la même valeur, et le potard tourné lentement ne bougeait jamais */
    if (id <= X_C && tox_abc(id) == -2)
        d = (d > 0 ? 1 : -1) * (tox_pr.nat == 2u ? 8 : 4);
    else if (TX[id].hi - TX[id].lo <= 40)               /* peu de valeurs : un cran à la fois */
        d = d > 0 ? 1 : -1;
    if (id == X_ARATE) {                                /* de la plus longue à la plus courte, comme Felucca */
        static const uint8_t order[6] = {0, 1, 4, 2, 5, 3};
        int32_t k = 0;
        while (k < 5 && order[k] != TT->p[P_ARATE])
            k++;
        tox_set(id, order[clamp(k + d, 0, 5)]);
        return;
    }
    tox_set(id, tox_get(id) + d);
}
/* un potard tourné vite avance plus vite (127 valeurs en un tour et demi) : x 1 au-delà de 30 ms par cran, x 5 au plus */
static int32_t tox_fast(uint32_t k, int32_t s)
{
    uint32_t ms = fm1_ms - S.enc_ms[k], a = (uint32_t)(s < 0 ? -s : s);
    S.enc_ms[k] = fm1_ms;
    ms /= a ? a : 1u;
    return s * (ms > 30u ? 1 : ms > 18u ? 2 : ms > 10u ? 3 : 5);
}
static void tox_turn(uint32_t k, int32_t d)
{
    if (S.page == PG_HOME)
        tox_go(PG_ALGO);
    if (S.page != PG_STEP)                              /* STEP : changer la note ne prend pas ALGORITHM, qui continue de choisir le pas */
        S.foc = (uint8_t)k;
    S.pop = POP_NONE;
    tox_bump(tox_item(S.page, k), d);
}
static void tox_select(int32_t d)
{
    uint32_t g, i, n;
    int32_t f = S.foc + d;
    if (S.page == PG_HOME) {
        tox_go(PG_ALGO);
        return;
    }
    if (f >= 0 && f < (int32_t)tox_items(S.page)) {
        S.foc = (uint8_t)f;
        return;
    }
    g = TPG[S.page].grp;
    n = TGRP_N[g];
    for (i = 0; i < n && TGRP[g][i] != (S.page == PG_SLICE ? PG_FX : S.page); i++)
        ;
    tox_go(TGRP[g][(i + (d > 0 ? 1u : n - 1u)) % n]);
    S.foc = (uint8_t)(d > 0 ? 0u : tox_items(S.page) - 1u);
}
static char *tox_two(char *o, int32_t v);               /* tox_draw.c */
#include "tox_patt.c"
static void tox_tap2(uint32_t a, uint32_t b) { tox_go(S.page == a ? b : a); }
static void tox_button(uint32_t b)                      /* un appui court */
{
    switch (b) {
    case B_HOME: tox_go(PG_HOME); break;
    case B_SCL: tox_tap2(PG_ALGO, PG_MOD); break;       /* (la touche SEL) */
    case B_EDIT: tox_tap2(PG_MIX, PG_FILT); break;
    case B_ENV: tox_go(PG_ENV); break;
    case B_LFO: tox_go(PG_LFO); break;
    case B_FX: tox_tap2(PG_FX, PG_SLICE); break;
    case B_GLO: tox_go(PG_PRST); break;
    case B_ARP: tox_go(PG_ARP); break;
    case B_SEQ: tox_go(S.page == PG_STEP ? PG_SEQ : S.page == PG_SEQ ? PG_PATT : PG_STEP); break;
    case B_PLAY:
        if (S.page == PG_PATT)
            tox_pat_launch(S.psel, 0);
        else
            transport_req = song.playing || seq_counting() ? 2 : 1;
        break;
    case B_REC: song.rec = song.rec ? 0 : 1; break;
    case B_SAVE: tox_go(PG_PATT); break;
    case B_OCTDN: song.octave = (int8_t)clamp(song.octave - 1, -3, 3); break;
    case B_OCTUP: song.octave = (int8_t)clamp(song.octave + 1, -3, 3); break;
    default: break;
    }
}
static void tox_clear(void)                             /* la boucle est vide */
{
    uint32_t i;
    fm1_irq_off();
    seq_release(TT);
    for (i = 0; i < NSTEP; i++)
        step_clear(&TT->step[i]);
    TT->rh_n = TT->rskip_n = 0;
    fm1_irq_on();
    S.chord = 0;
    S.edited = 1;
}
static void tox_step_next(uint32_t i) { S.cur = (int16_t)((i + 1u) % tox_len()); }
/* REC, boucle arrêtée : chaque note va dans le pas marqué, puis le marqueur avance. En POLY, les touches tenues ensemble font un accord,
 * dans le même pas : le marqueur attend que toutes soient relâchées (tox_chord_end) */
static void tox_step_rec(uint32_t notes)
{
    uint32_t k;
    for (k = 0; k < 27u; k++)
        if ((notes >> k) & 1u) {
            uint32_t i = (uint32_t)S.cur % tox_len(), n = kb_map(TT, k);
            if (n > 127u)
                continue;
            n = (uint32_t)clamp((int32_t)n - TT->p[P_TRANS], 0, 127);
            S.edited = 1;
            if (S.chord && tox_note_at(S.chord_at)) {
                tox_add_note(S.chord_at, (int32_t)n);
                S.chord |= 1u << k;
                continue;
            }
            if (tox_note_at(i)) {                       /* une nouvelle prise remplace tout l'accord */
                fm1_irq_off();
                TT->step[i].n = 1;
                fm1_irq_on();
            }
            tox_set_note(i, (int32_t)n);
            tox_set_long(i, 1);
            if (trk_vmode(TT) == V_POLY) {
                S.chord = 1u << k;
                S.chord_at = i;
            } else
                tox_step_next(i);
        }
}
/* à chaque passage, avant les nouvelles touches : l'accord finit quand sa dernière touche est relâchée, ou si REC ou PLAY change */
static void tox_chord_end(void)
{
    if (!S.chord)
        return;
    S.chord &= fm1_in.notes;
    if (!song.rec || song.playing)
        S.chord = 0;
    if (!S.chord && S.cur == (int32_t)S.chord_at)       /* (sauf si on a choisi un autre pas entre-temps) */
        tox_step_next(S.chord_at);
}
/* EDIT tenu + une touche noire : OP1..OP6, PIT, GLO, MONO, POLY (leur nom est imprimé sur la machine) */
static void tox_edit_keys(uint32_t keys)
{
    static const uint8_t pg[8] = {PG_ALGO, PG_MOD, PG_MIX, PG_FILT, PG_ENV, PG_LFO, PG_ALGO, PG_PRST};
    uint32_t k, i;
    for (k = 0; k < 27u; k++) {
        if (!((keys >> k) & 1u))
            continue;
        S.used |= 1u << B_EDIT;
        i = key_place(k);
        if (!key_black(k) || i > 9u)
            continue;
        if (i < 8u) {
            tox_go(pg[i]);
            S.foc = i == 6u ? 3 : 0;
        } else {
            tox_set(X_VMODE, (int32_t)i - 8);
            tox_msg(N_TVMODE[i - 8u], 1000);
        }
    }
}

/* SEQ tenu + une des 16 premières touches : lance ce pattern, depuis n'importe quelle page */
static void tox_seq_keys(uint32_t keys)
{
    uint32_t k;
    S.used |= 1u << B_SEQ;
    for (k = 0; k < TOX_NPAT; k++)
        if ((keys >> k) & 1u) {
            tox_pat_launch(k, 1);
            return;                                     /* (deux touches à la fois : la plus basse) */
        }
}

#define TOX_SAVE_MS 250                                 /* SAVE tenu : la barre apparaît ; à 1 s, c'est enregistré */
#define TOX_REC_MS 600                                  /* REC tenu : le pop-up CLEAR ? apparaît */
/* chaque passage de la boucle principale (main.c), comme ui_input */
static void tox_input(void)
{
    uint32_t pressed = fm1_input_edges(0), notes = fm1_input_note_edges(), now = fm1_ms, down = 0, hit = 0, up, b, k, lk;
    static uint32_t was;
    int32_t d;
    /* ce que Felucca fait à chaque passage et dont le reste du firmware a besoin (ui_input.c ui_input) */
    midi_take();
    fx_usb_fixed = (ui_prefs & PREF_USB_FIXED) != 0u;
    click_mode = cin_bars = 0;                          /* ni métronome ni décompte : rien ici ne permettrait de les couper */
    usb_serial_apply();
    settings_later_poll();
    kb_mask = 1u << panel.btn[B_EDIT] | 1u << panel.btn[B_SEQ];   /* une touche pressée avec EDIT ou SEQ ne sonne pas (seq.c keyboard_block) */
    kb_lock = 0;
    perf_mask = 0;
    song.grid = 0;
    song.seq_mode = 0;
    song.sel = 0;
    if (scr_input(pressed, notes))                      /* l'écran éteint : le geste qui le rallume ne fait rien d'autre */
        return;
    tox_pat_follow();
    tox_sync();
    if (ui.msg_t && ui.msg[0]) {                        /* un message de Felucca (mise à jour, 2e cœur...) */
        ui.msg_t = 0;
        tox_msg(ui.msg, 1800);
    }
    if (clock_lost) {                                   /* PLAY sans horloge externe, ou câble retiré : la lecture s'est arrêtée (seq.c) */
        tox_msg(clock_lost == 1u ? "PAS D'HORLOGE USB" : "PAS D'HORLOGE TRS", 1800);
        clock_lost = 0;
    }
    for (b = 0; b < NB; b++) {
        down |= ((fm1_in.buttons >> panel.btn[b]) & 1u) << b;
        hit |= ((pressed >> panel.btn[b]) & 1u) << b;
    }
    up = (was | hit) & ~down;                           /* (un appui plus court qu'un passage : pressé et relâché d'un coup) */
    was = down;
    lk = kb_layer & ~S.kb_seen;                         /* les touches prises par EDIT ou SEQ */
    S.kb_seen = kb_layer;
    if (lk && ((down | up) >> B_EDIT & 1u))
        tox_edit_keys(lk);
    else if (lk)
        tox_seq_keys(lk);
    if ((down >> B_OCTDN & 1u) && (down >> B_OCTUP & 1u))
        S.used |= 1u << B_OCTDN | 1u << B_OCTUP;        /* le mode de secours (main.c), pas un changement d'octave */
    /* effacer les notes : REC tenu 2 s, ou REC tenu + PLAY 1 s. Le pop-up n'arrive qu'après TOX_REC_MS : un appui normal sur REC ne le montre
     * pas ; dès qu'il est là, relâcher annule tout (REC ne change pas). Jouer une touche avec REC tenu n'efface jamais rien.
     * Sur PATT, REC seul tenu 3 s efface le pattern choisi, et jamais les notes ; choisir une autre case annule */
    if (hit >> B_REC & 1u)
        S.rec_t = now | 1u;
    if (!(down >> B_REC & 1u) || notes)
        S.rec_t = 0;
    if ((hit >> B_PLAY & 1u) && (down >> B_REC & 1u)) {
        S.used |= 1u << B_PLAY | 1u << B_REC;
        S.clr_t = now | 1u;
        S.clr_ms = 1000;
        S.clr_pat = 0;
        S.rec_t = 0;
    } else if (S.rec_t && !S.clr_t && (int32_t)(now - S.rec_t) >= TOX_REC_MS) {
        S.used |= 1u << B_REC;
        S.clr_t = S.rec_t;                              /* (la barre compte depuis l'appui) */
        S.clr_pat = S.page == PG_PATT ? (uint8_t)(S.psel + 1u) : 0u;
        S.clr_ms = S.clr_pat ? 3000 : 2000;
        S.rec_t = 0;
        if (S.clr_pat && !tox_pats[S.psel].used) {
            S.clr_t = 0;
            tox_pat_msg("PATTERN ", S.psel, " VIDE");
        }
    }
    if (S.clr_t) {
        if (!(down >> B_REC & 1u) || (S.clr_ms == 1000u ? !(down >> B_PLAY & 1u) : notes != 0u) ||
            (S.clr_pat && (S.page != PG_PATT || S.psel + 1u != S.clr_pat))) {
            S.clr_t = 0;
            S.pop = POP_NONE;
        } else if ((int32_t)(now - S.clr_t) >= (int32_t)S.clr_ms) {    /* (signé : now | 1 peut être 1 ms en avance) */
            S.clr_t = 0;
            if (S.clr_pat) {
                tox_pat_erase(S.psel);
                tox_pat_said("EFFACE ", S.psel);
            } else {
                tox_clear();
                tox_msg("CLEAR", 1000);
            }
        } else {
            tox_pop(POP_CLEAR, 200);
        }
    }
    /* SAVE tenu 1 s : enregistre le pattern ; relâché avant, rien */
    if (hit >> B_SAVE & 1u)
        S.save_t = now | 1u;
    if (!(down >> B_SAVE & 1u)) {
        S.save_t = 0;
        if (S.pop == POP_SAVE)
            S.pop = POP_NONE;
    } else if (S.save_t && (int32_t)(now - S.save_t) >= 1000) {
        uint32_t to = tox_pat_target();
        S.save_t = 0;
        S.used |= 1u << B_SAVE;
        tox_pat_save(to);
        tox_pat_said("SAUVE ", to);
    } else if (S.save_t && (int32_t)(now - S.save_t) >= TOX_SAVE_MS) {
        S.used |= 1u << B_SAVE;
        tox_pop(POP_SAVE, 200);
    }
    /* HOME tenu : la version, la batterie, les auteurs et la licence */
    if (hit >> B_HOME & 1u)
        S.home_t = now | 1u;
    if (!(down >> B_HOME & 1u)) {
        S.home_t = 0;
        if (S.pop == POP_INFO)
            S.pop = POP_NONE;
    } else if (S.home_t && (int32_t)(now - S.home_t) > 600) {
        tox_pop(POP_INFO, 1000);
        S.used |= 1u << B_HOME;
    }
    /* EDIT, OCT, REC, HOME, SEQ et SAVE ont un rôle quand on les tient : leur appui court compte au relâchement. Les autres : tout de suite */
    for (b = 0; b < NB; b++) {
        uint32_t late = b == B_EDIT || b == B_OCTDN || b == B_OCTUP || b == B_REC || b == B_HOME || b == B_SEQ || b == B_SAVE;
        if (((late ? up : hit) >> b & 1u) && !(S.used >> b & 1u))
            tox_button(b);
        if (up >> b & 1u)
            S.used &= ~(1u << b);
    }
    tox_chord_end();
    if (song.rec) {
        if (notes & ~kb_layer) {
            if (!song.playing)
                tox_step_rec(notes & ~kb_layer);
            S.edited = 1;
        }
    }
    for (k = 0; k < 4u; k++)
        if ((d = panel_enc(EN_K1 + k)) != 0)
            tox_turn(k, tox_fast(k, d));
    if ((d = panel_enc(EN_PRESET)) != 0)
        tox_preset(d);
    if ((d = panel_enc(EN_SELECT)) != 0)
        for (k = 0; k < 8u && d; k++, d -= d > 0 ? 1 : -1)
            tox_select(d > 0 ? 1 : -1);
    if ((d = panel_enc(EN_ALGO)) != 0) {
        uint32_t oct = down & (1u << B_OCTDN | 1u << B_OCTUP);
        if (oct) {
            char m[24] = "TRANSPOSE ";
            S.used |= oct;
            panic_req |= 1u;                            /* (une touche tenue garderait l'ancienne hauteur) */
            TT->p[P_TRANS] = (int16_t)clamp(TT->p[P_TRANS] + d, -12, 12);
            tox_dec(m + 10, TT->p[P_TRANS], 1);
            tox_msg(m, 1000);
        } else if (S.page == PG_HOME) {
            tox_algo(d);
        } else {
            if (S.page == PG_PATT)
                S.pop = POP_NONE;
            tox_bump(S.page == PG_PATT ? X_PATT : tox_item(S.page, S.foc), d);   /* (PATT : toujours la case) */
        }
    }
}

/* ================================================================ les LED : le bouton de la page, PLAY, REC, l'octave ; les touches qui sonnent */
static void tox_leds(void)
{
    uint8_t nl[FM1_NCOL] = {0}, nd[FM1_NCOL] = {0};
    uint32_t k, c, keys = 0, dim = settings_leds == LEDS_DIM || settings_leds == LEDS_DIM_LO, edit, seq;
    int32_t o = song.octave, bl = (fm1_ms / (o == 1 || o == -1 ? 500u : 180u)) & 1u, sh = o * 12 + TT->p[P_TRANS] + 53;
    static uint8_t ready;
    if (fm1_led_anim_on())                              /* l'animation de l'allumage */
        return;
    if (!ready) {
        led_pos_init();
        ready = 1;
    }
    led_put(nl, panel.btn[TPG[S.page].btn], 1);
    led_put(nl, panel.btn[B_REC], song.rec);
    led_put(nl, panel.btn[B_OCTDN], o < 0 && (o == -3 || bl));
    led_put(nl, panel.btn[B_OCTUP], o > 0 && (o == 3 || bl));
    for (k = 0; k < NVOICE; k++)
        if (TT->v[k].active && TT->v[k].gate && (uint32_t)(TT->v[k].note - sh) < 27u)
            keys |= 1u << (TT->v[k].note - sh);
    edit = (fm1_in.buttons >> panel.btn[B_EDIT]) & 1u;
    seq = (fm1_in.buttons >> panel.btn[B_SEQ]) & 1u;    /* SEQ tenu : les patterns enregistrés s'allument */
    for (k = 0; k < 27u; k++) {
        if (edit)
            keys = (keys & ~(1u << k)) | (uint32_t)(key_black(k) && key_place(k) < 10u) << k;
        else if (seq)
            keys = (keys & ~(1u << k)) | (uint32_t)(k < TOX_NPAT && tox_pats[k].used) << k;
        led_put(nl, 14u + k, (int)(((keys | (fm1_in.notes & ~kb_layer)) >> k) & 1u));
        led_put(nd, 14u + k, 1);
    }
    for (k = 0; k < NB; k++)
        led_put(nd, panel.btn[k], 1);
    if (song.playing) {
        led_clear(nd, panel.btn[B_PLAY]);
        nl[LED_PLAY_GREEN >> 3] |= (uint8_t)(1u << (LED_PLAY_GREEN & 7u));
    }
    fm1_led_dim_level(settings_leds == LEDS_DIM_LO);
    for (c = 0; c < FM1_NCOL; c++) {
        fm1_led_dim[c] = dim ? nd[c] : 0u;
        fm1_led_breath[c] = fm1_led_mid[c] = 0;
        fm1_led[c] = nl[c];
    }
}

#include "tox_draw.c"
