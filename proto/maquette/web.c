/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les fonctions appelées par la maquette (WebAssembly). Compilé sans bibliothèque C : la page fournit memset et memcpy. */
#include <stddef.h>
#include <stdint.h>
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
#include "machine.c"
#define AN_SWAP(c) (c)
#include "../../firmware/src/tox_anim.c"                /* les animations de l'accueil : celles du firmware, telles quelles */
static int16_t w_buf[2048 * 2];
void w_init(void) { m_init(); }
void w_load(int32_t i) { m_load((uint32_t)i); }
int32_t w_get(int32_t id) { return m_get(id); }
void w_set(int32_t id, int32_t v) { m_set(id, v); }
int32_t w_lo(int32_t id) { return M_DESC[id].lo; }
int32_t w_hi(int32_t id) { return M_DESC[id].hi; }
void w_key(int32_t n, int32_t on) { m_key(n, on); }
void w_clear(void) { m_clear(); M.edited = 1; }
void w_pat_save(int32_t n) { m_pat_save(n); }
void w_pat_erase(int32_t n) { m_pat_erase(n); }
void w_pat_go(int32_t n) { m_pat_go(n); }
step_t *w_steps(void) { return M.st; }
int32_t *w_look(void) { return m_look(); }
/* l'image de l'accueil, AN_W x AN_H, RGB565 : la même scène, les mêmes entrées que tox_draw.c. dt : ms depuis la précédente */
uint16_t *w_anim(int32_t view, int32_t dt)
{
    static uint16_t px[AN_W * AN_H];
    uint32_t k, vi = 0, on = 0;
    for (k = 0; k < NVOICE; k++)
        if (trk[0].v[k].active && (!on || trk[0].v[k].age > trk[0].v[vi].age)) {
            vi = k;
            on = 1;
        }
    trk[0].v[vi].env_out = trk[0].v[vi].env >> 9;       /* (la maquette ne le remplit pas) */
    AN.wave = m_scope;
    AN.wpos = (uint32_t)m_scope_w;
    AN.inc = m_scope_inc;
    AN.out = M.peak;
    M.peak = 0;
    AN.st = m_pa.wave == SFX_ALGO ? sfx_alg_state((sfx_part_t *)ENG_MEM(0), vi) : 0;
    AN.a = clamp(m_get(M_A), 0, 127);
    AN.b = clamp(m_get(M_B), 0, 127);
    AN.c = clamp(m_get(M_C), 0, 127);
    an_tick((uint32_t)view, (uint32_t)dt, on ? &trk[0].v[vi] : 0);
    an_draw(px);
    return px;
}
int16_t *w_render(int32_t blocks)
{
    int32_t i;
    for (i = 0; i < blocks && i < 64; i++)
        m_block(w_buf + i * (int32_t)CTL * 2);
    return w_buf;
}
