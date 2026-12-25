/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Un extrait sonore : sons LIGNE COMPO A B C SECONDES > brut (stéréo, 16 bits, 44 100 Hz). Appelé par sons.py. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "machine.c"

int main(int argc, char **argv)
{
    static int16_t b[CTL * 2];
    int32_t i, n;
    if (argc != 7)
        return 1;
    m_init();
    m_load((uint32_t)atoi(argv[1]));
    if (atoi(argv[2]))
        for (i = 0; i < 3; i++)
            m_set(M_CA + i, atoi(argv[3 + i]));
    m_set(M_COMPO, atoi(argv[2]));
    m_set(M_PLAY, 1);
    n = atoi(argv[6]) * (int32_t)FS / (int32_t)CTL;
    for (i = 0; i < n; i++) {
        m_block(b);
        if (fwrite(b, sizeof b, 1, stdout) != 1)
            return 1;
    }
    return 0;
}
