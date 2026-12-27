/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Contrôles de la machine simulée, sous sanitizers. PART / N : une part du travail, pour lancer N processus en parallèle.
 *   essai presets PART N   chaque preset ~3,4 s : niveau, crête d'une voix (24000 au plus), silence (une ligne JSON)
 *   essai hasard PART N    réglages, touches et boucles au hasard : débordements, accès hors tableau
 *   essai patterns         sauver, relancer : tout revient, et le changement tombe pile à la fin de la boucle
 *   essai cout             instructions par échantillon et par voix de chaque algo (compteur de macOS), sans la chaîne */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <libproc.h>
#include <unistd.h>
#include "machine.c"

static uint64_t instr(void)
{
    struct rusage_info_v4 r;
    proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&r);
    return r.ri_instructions;
}
static void presets(uint32_t part, uint32_t of)
{
    static int16_t b[CTL * 2];
    uint32_t i, k, j;
    for (i = part; i < NELEM(PRESETS); i += of) {
        double e = 0, pk = 0;
        uint32_t act = 0;
        m_init();
        m_load(i);
        m_set(M_PLAY, 1);
        for (k = 0; k < 4725; k++) {
            double be = 0;
            m_block(b);
            for (j = 0; j < CTL * 2; j++) {
                double x = b[j] * 127.0 / M.v[M_MASTER];
                be += x * x;
                pk = fabs(x) > pk ? fabs(x) : pk;
            }
            if (be / (CTL * 2) > 1600.0) {
                e += be / (CTL * 2);
                act++;
            }
        }
        printf("{\"i\": %u, \"rms\": %.0f, \"peak\": %.0f, \"active\": %.2f, \"vpeak\": %d}\n", i, act ? sqrt(e / act) : 0.0, pk, act / 4725.0, M.vpeak);
    }
}
static int hasard(uint32_t part, uint32_t of)
{
    static int16_t b[CTL * 2];
    int32_t sd = 1234 + (int32_t)part * 77;
    uint32_t r, k, n = 0;
    int32_t top = 0;
    for (r = part; r < 1200; r += of) {
        if (r % 40 < of)
            m_init();
        m_load(noise32(&sd));
        for (k = 0; k < 12; k++)
            m_set((int32_t)(noise32(&sd) % M_NPARAM), (int32_t)(noise32(&sd) % 280u) - 24);
        m_set(M_PLAY, (int32_t)(noise32(&sd) % 3u) != 0);
        for (k = 0; k < 420; k++) {
            if (!(noise32(&sd) % 40u))
                m_key(53 + (int32_t)(noise32(&sd) % 27u), (int32_t)(noise32(&sd) & 1u));
            if (!(noise32(&sd) % 90u))
                m_set((int32_t)(noise32(&sd) % M_NPARAM), (int32_t)(noise32(&sd) % 280u) - 24);
            if (!(noise32(&sd) % 60u))
                m_pat_save((int32_t)(noise32(&sd) & 15u));
            if (!(noise32(&sd) % 50u))
                m_pat_go((int32_t)(noise32(&sd) % 18u) - 1);
            m_block(b);
            if (!(k & 63u))
                m_look();
            n++;
        }
        top = M.vpeak > top ? M.vpeak : top;
    }
    printf("part %u : %u blocs, crête d'une voix %d / %d\n", part, n, top, VOICE_FS);
    return top > VOICE_FS;
}
#define VRAI(c) do { if (!(c)) { printf("patterns, ligne %d : %s\n", __LINE__, #c); return 1; } } while (0)
static int patterns(void)
{
    static int16_t b[CTL * 2];
    int32_t k, was;
    m_init();
    VRAI(!m_pat_dirty());                               /* la boucle du preset n'est pas à l'utilisateur */
    VRAI(!M.v[M_PBPM]);                                 /* TEMPO sur GARDE au départ */
    m_set(M_PBPM, 1);
    m_load(3);
    m_set(M_CUT, 33); m_set(M_BPM, 150); m_set(M_LEN, 1); m_set(M_LRATE, 99); m_set(M_STEP, 5); m_set(M_SNOTE, 77);
    VRAI(m_pat_dirty());
    m_pat_save(0);
    VRAI(!m_pat_dirty());
    m_set(M_CUT, 34);
    VRAI(!m_pat_dirty());                               /* un son retouché n'arrête pas le jeu */
    m_load(200 % NELEM(PRESETS));
    m_set(M_CUT, 90); m_set(M_BPM, 120); m_set(M_LEN, 0); m_set(M_SNOTE, 40);
    m_pat_save(1);
    m_pat_go(7);                                        /* case libre : rien */
    VRAI(MP.cur == 1 && !M.v[M_PLAY]);
    m_pat_go(0);                                        /* à l'arrêt : tout de suite */
    VRAI(MP.cur == 0 && M.v[M_PLAY] && m_get(M_CUT) == 33 && M.v[M_BPM] == 150 && M.v[M_LEN] == 1 && M.v[M_LRATE] == 99 && m_get(M_SNOTE) == 77);
    VRAI(M.pr == &PRESETS[3] && !m_pat_dirty());
    for (k = 0; k < 300; k++)
        m_block(b);
    m_pat_go(1);                                        /* FIN */
    for (was = M.step; MP.cur == 0; was = MP.cur ? was : M.step)
        m_block(b);
    VRAI(was == 15 && M.step == 0 && MP.next == -1 && M.v[M_BPM] == 120 && m_get(M_CUT) == 90);
    m_set(M_PSTART, 1); m_set(M_PSND, 0); m_set(M_PBPM, 0);
    while (M.step != 2)
        m_block(b);
    m_pat_go(0);                                        /* DIRECT, sans le son ni le tempo */
    while (MP.cur == 1)
        m_block(b);
    VRAI(M.step == 3 && M.v[M_BPM] == 120 && m_get(M_CUT) == 90 && m_get(M_SNOTE) == 77);
    m_pat_go(1);
    m_set(M_PLAY, 0);                                   /* l'arrêt annule celui qui attend */
    VRAI(MP.next == -1 && MP.cur == 0);
    m_pat_erase(1);                                     /* un autre : la boucle en cours reste */
    VRAI(!MP.p[1].pr && MP.p[0].pr && m_get(M_SNOTE) == 77 && !m_pat_dirty());
    m_pat_erase(0);                                     /* celui en cours : sa boucle reste, rien à perdre tant qu'on n'y touche pas */
    VRAI(!MP.p[0].pr && m_get(M_SNOTE) == 77 && !m_pat_dirty());
    m_set(M_SNOTE, 76);
    VRAI(m_pat_dirty());
    printf("patterns : bon, %u octets chacun dans la maquette\n", (unsigned)sizeof(pat_t));
    return 0;
}
static int accords(void)
{
    static int16_t b[CTL * 2];
    step_t *s = M.st;
    int32_t k, n;
    m_init();
    m_set(M_VMODE, 1); m_clear(); m_set(M_STEP, 0); m_set(M_REC, 1);
    m_key(60, 1); m_key(64, 1); m_key(67, 1);           /* tenues ensemble : un seul pas */
    VRAI(M.v[M_STEP] == 0);
    m_key(60, 0); m_key(64, 0);
    VRAI(M.v[M_STEP] == 0);
    m_key(67, 0);
    VRAI(M.v[M_STEP] == 1 && s[0].note[0] == 60 && s[0].note[1] == 64 && s[0].note[2] == 67 && s[0].note[3] == -1);
    for (k = 0; k < 5; k++) m_key(60 + k, 1);           /* 4 au plus */
    for (k = 0; k < 5; k++) m_key(60 + k, 0);
    VRAI(M.v[M_STEP] == 2 && s[1].note[3] == 63);
    m_set(M_REC, 0); m_set(M_STEP, 0);
    m_set(M_SNOTE, 57);                                 /* tout l'accord bouge */
    VRAI(m_get(M_SNOTE) == 57 && s[0].note[1] == 61 && s[0].note[2] == 64);
    m_set(M_SNOTE, 127);
    VRAI(m_get(M_SNOTE) == 120 && s[0].note[2] == 127);
    m_set(M_SNOTE, 60);
    m_pat_save(0);
    VRAI(!m_pat_dirty());
    s[0].note[2] = 68;                                  /* une seule note de l'accord change : pas sauvé */
    VRAI(m_pat_dirty());
    s[0].note[2] = 67;
    m_set(M_PLAY, 1);
    m_block(b);
    for (k = 0, n = 0; k < (int32_t)NVOICE; k++) n += trk[0].v[k].active && M.tag[k] == TAG_SEQ;
    VRAI(n == 3 || (sfx_poly(&trk[0]) && n == (int32_t)sfx_poly(&trk[0])));
    m_clear(); m_set(M_REC, 1);                         /* boucle lancée : l'accord va dans le pas qui joue */
    m_key(60, 1); m_key(64, 1); m_key(60, 0); m_key(64, 0);
    for (k = 0, n = 0; k < 64; k++) n += s[k].note[0] == 60 && s[k].note[1] == 64;
    VRAI(n == 1);
    m_set(M_PLAY, 0); m_clear(); m_set(M_VMODE, 0); m_set(M_STEP, 0);
    m_key(60, 1); m_key(64, 1); m_key(60, 0); m_key(64, 0);     /* MONO : une touche, un pas */
    VRAI(M.v[M_STEP] == 2 && s[0].note[1] == -1 && s[1].note[0] == 64);
    m_clear(); m_set(M_STEP, 0); m_set(M_TRANS, 5);
    m_key(60, 1); m_key(60, 0);
    VRAI(s[0].note[0] == 60);                           /* TRANSPOSE n'est pas compté deux fois */
    printf("accords : bon\n");
    return 0;
}
static void cout(void)
{
    static const uint8_t P[4][3] = {{64, 64, 64}, {127, 127, 127}, {10, 100, 40}, {100, 30, 127}};
    static uint32_t st[SFX_LINE / 4u];
    uint32_t a, k, i;
    int32_t b[CTL];
    volatile int32_t sink = 0;
    for (a = 0; a < NELEM(ALGS); a++) {
        double top = 0;
        for (k = 0; k < 8; k++) {
            alg_in_t in = {pitch_inc((k & 1u ? 60 : 84) * 16), {P[k / 2][0] << 8, P[k / 2][1] << 8, P[k / 2][2] << 8}, 100, 1};
            uint64_t t0;
            double c;
            memset(st, 0, sizeof st);
            if (ALGS[a].seed_at != 255)
                *(int32_t *)(void *)((uint8_t *)st + ALGS[a].seed_at) = 12345;
            if (ALGS[a].on)
                ALGS[a].on(st);
            for (i = 0; i < 20; i++)
                ALGS[a].run(st, &in, b, CTL);
            t0 = instr();
            for (i = 0; i < 1000; i++) {
                ALGS[a].run(st, &in, b, CTL);
                sink += b[0];
            }
            c = (double)(instr() - t0) / (1000 * CTL);
            top = c > top ? c : top;
        }
        printf("%-9s %5.0f instructions, %4u octets par voix\n", ALGS[a].name, top, ALGS[a].size);
    }
    (void)sink;
    printf("mémoire de la piste : %u octets sur %u, plus LENIA %u\n", (unsigned)sizeof(sfx_part_t), ENG_MEM_PART, (unsigned)sizeof alg_len);
}
int main(int argc, char **argv)
{
    uint32_t part = argc > 2 ? (uint32_t)atoi(argv[2]) : 0, of = argc > 3 ? (uint32_t)atoi(argv[3]) : 1;
    if (argc > 1 && !strcmp(argv[1], "presets"))
        presets(part, of);
    else if (argc > 1 && !strcmp(argv[1], "hasard"))
        return hasard(part, of);
    else if (argc > 1 && !strcmp(argv[1], "patterns"))
        return patterns() || accords();
    else
        cout();
    return 0;
}
