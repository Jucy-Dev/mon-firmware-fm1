/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Contrôles de la machine simulée, sous sanitizers. PART / N : une part du travail, pour lancer N processus en parallèle.
 *   essai presets PART N   chaque preset ~3,4 s : niveau, crête d'une voix (24000 au plus), silence (une ligne JSON)
 *   essai hasard PART N    réglages, touches, boucles et compositions au hasard : débordements, accès hors tableau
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
    else
        cout();
    return 0;
}
