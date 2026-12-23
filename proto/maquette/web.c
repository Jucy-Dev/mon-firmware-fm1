/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les fonctions appelées par la maquette (WebAssembly). Compilé sans bibliothèque C : la page fournit memset et memcpy. */
#include <stddef.h>
#include <stdint.h>
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
#include "machine.c"
static int16_t w_buf[2048 * 2];
void w_init(void) { m_init(); }
void w_load(int32_t i) { m_load((uint32_t)i); }
int32_t w_get(int32_t id) { return m_get(id); }
void w_set(int32_t id, int32_t v) { m_set(id, v); }
int32_t w_lo(int32_t id) { return M_DESC[id].lo; }
int32_t w_hi(int32_t id) { return M_DESC[id].hi; }
void w_key(int32_t n, int32_t on) { m_key(n, on); }
void w_clear(void) { m_clear(); M.edited = 1; }
step_t *w_steps(void) { return M.st; }
int32_t *w_look(void) { return m_look(); }
int32_t *w_events(void) { return m_ev; }
int16_t *w_scope(void) { return m_scope; }
int16_t *w_lenia(void) { return alg_len.g[alg_len.cur]; }
int16_t *w_render(int32_t blocks)
{
    int32_t i;
    for (i = 0; i < blocks && i < 64; i++)
        m_block(w_buf + i * (int32_t)CTL * 2);
    return w_buf;
}
