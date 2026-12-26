/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Un extrait sonore : sons LIGNE SECONDES > brut (stéréo, 16 bits, 44 100 Hz). Appelé par sons.py. */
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
    if (argc != 3)
        return 1;
    m_init();
    m_load((uint32_t)atoi(argv[1]));
    m_set(M_PLAY, 1);
    n = atoi(argv[2]) * (int32_t)FS / (int32_t)CTL;
    for (i = 0; i < n; i++) {
        m_block(b);
        if (fwrite(b, sizeof b, 1, stdout) != 1)
            return 1;
    }
    return 0;
}
