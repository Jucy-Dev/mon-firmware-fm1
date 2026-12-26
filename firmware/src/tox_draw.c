/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Le dessin de l'interface TOXIC (inclus par tox_ui.c) : les primitives, les 25 animations de l'accueil, les pages, les pop-ups. Positions, tailles
 * et couleurs : celles de la maquette. Coordonnées de l'écran (240 x 240) partout ; la région en cours découpe.
 *
 * Unités : px, ou Q8 (1/256 de px) quand c'est écrit ; angles en tours, 2^32 = un tour (sine_i : Q15) ; réglages 0 .. 127. */

enum { C_BG = 0x0801, C_V1 = 0xC81E, C_GLOW = 0xB89F, C_V2 = 0x895C, C_ROSE = 0xE21F, C_W = 0xFFFF, C_DIM = 0xC618, C_V2L = 0xA2FE, C_LINE = 0x40AD,
       C_MID = 0x50D1, C_OFF = 0x2868, C_CELL = 0x1864, C_BEAT = 0x2086 };
#define TURN(a, b) ((uint32_t)((0x100000000ull * (a)) / (b)))       /* a / b de tour, constantes seulement */

/* ================================================================ primitives */
static struct { int32_t x, y, w, h, cx0, cx1; uint32_t sum; uint8_t dry; } R;     /* la région ; cx0..cx1 : découpe en plus */
static uint32_t tox_sum[8];                             /* la somme de chaque région à l'écran */

static void td_mix(uint32_t v) { R.sum = (R.sum ^ v) * 16777619u; R.sum ^= R.sum >> 15; }
static void td_box(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c)
{
    int32_t x1 = x + (w < 1 ? 1 : w), y1 = y + (h < 1 ? 1 : h);
    x = x < R.x ? R.x : x;
    y = y < R.y ? R.y : y;
    x1 = x1 > R.x + R.w ? R.x + R.w : x1;
    y1 = y1 > R.y + R.h ? R.y + R.h : y1;
    if (x >= x1 || y >= y1)
        return;
    if (R.dry) {
        td_mix((uint32_t)x | (uint32_t)y << 8 | (uint32_t)x1 << 16 | (uint32_t)y1 << 24);
        td_mix(c | (uint32_t)(x1 ^ y1) << 16);
        return;
    }
    cv_rect(x - R.x, y - R.y, x1 - x, y1 - y, (uint16_t)c);
}
/* un carré de z px centré sur un point Q8, arrondi au pixel */
static void td_dot(int32_t xq, int32_t yq, int32_t z, uint32_t c) { td_box((xq - z * 128 + 128) >> 8, (yq - z * 128 + 128) >> 8, z, z, c); }
static void td_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t c)
{
    if (R.dry) {
        td_mix((uint32_t)(x0 & 0xFFFF) | (uint32_t)y0 << 16);
        td_mix((uint32_t)(x1 & 0xFFFF) | (uint32_t)y1 << 16);
        td_mix(c);
        return;
    }
    cv_line(x0 - R.x, y0 - R.y, x1 - R.x, y1 - R.y, (uint16_t)c);
}
/* une courbe, point après point */
static struct { int32_t x, y; uint32_t c; uint8_t on; } td_p;
static void td_poly(uint32_t c) { td_p.on = 0; td_p.c = c; }
static void td_to(int32_t x, int32_t y)
{
    if (td_p.on)
        td_line(td_p.x, td_p.y, x, y, td_p.c);
    td_p.x = x;
    td_p.y = y;
    td_p.on = 1;
}
static uint16_t td_rgb(int32_t r, int32_t g, int32_t b)
{
    r = clamp(r, 0, 255);
    g = clamp(g, 0, 255);
    b = clamp(b, 0, 255);
    return (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
}
static uint16_t td_grad(int32_t m)                      /* du violet secondaire au violet principal, m 0 .. 256 */
{
    return td_rgb(138 + (65 * m >> 8), 43 - (43 * m >> 8), 226 + (19 * m >> 8));
}
static const uint8_t *td_glyph(char ch)
{
    uint32_t i = (uint8_t)ch;
    return TOX_FONT[i >= 32u && i - 32u < TOX_FN ? i - 32u : (uint32_t)('?' - 32)];
}
static int32_t td_w(const char *s, int32_t z)           /* largeur ; z = 8, 16 ou 24 px */
{
    int32_t w = 0;
    while (*s)
        w += td_glyph(*s++)[0];
    return w * (z >> 3);
}
/* y : la ligne de base ; al : 0 à gauche de x, 1 centré, 2 à droite ; len : lettres au plus. Rend le x de la fin */
static int32_t td_textn(const char *s, uint32_t len, int32_t x, int32_t y, int32_t z, uint32_t c)
{
    int32_t n = z >> 3, k, b;
    for (; *s && len; s++, len--) {
        const uint8_t *g = td_glyph(*s);
        if (R.dry)
            td_mix((uint8_t)*s | (uint32_t)(x & 0xFFF) << 8 | (uint32_t)(y & 0xFFF) << 20);
        else
            for (k = 1; k < 12; k++)
                for (b = 0; g[k] >> b; b++)
                    if ((g[k] >> b) & 1)
                        td_box(x + (b - 1) * n, y + (k - 9) * n, n, n, c);
        x += g[0] * n;
    }
    if (R.dry)
        td_mix(c | (uint32_t)z << 16);
    return x;
}
static void td_text(const char *s, int32_t x, int32_t y, int32_t z, uint32_t c, int32_t al)
{
    int32_t w = td_w(s, z);
    td_textn(s, 255, al == 1 ? x - (w >> 1) : al ? x - w : x, y, z, c);
}
/* le texte coupé en lignes de w px : dessine les max premières (al comme td_text) ; rend le nombre de lignes. max = 0 : compte seulement */
static int32_t td_wrap(const char *s, int32_t x, int32_t y, int32_t w, int32_t z, int32_t lead, int32_t max, uint32_t c, int32_t al)
{
    int32_t n = 0, sp = td_w(" ", z);
    while (*s) {
        const char *e = s, *end = s;
        int32_t lw = 0;
        for (;;) {                                      /* un mot de plus, tant qu'il tient */
            int32_t ww = 0;
            const char *q = e;
            while (*q && *q != ' ')
                ww += td_glyph(*q++)[0] * (z >> 3);
            if (end != s && lw + sp + ww > w)
                break;
            lw += ww + (end != s ? sp : 0);
            end = q;
            if (!*q)
                break;
            e = q + 1;
        }
        if (n < max)
            td_textn(s, (uint32_t)(end - s), al == 1 ? x - (lw >> 1) : x, y + n * lead, z, c);
        n++;
        s = *end ? end + 1 : end;
    }
    return n;
}
static int32_t td_sqrt(uint32_t v)                      /* racine entière */
{
    uint32_t r = 0, b = 1u << 30;
    for (; b; b >>= 2) {
        if (v >= r + b) {
            v -= r + b;
            r = (r >> 1) + b;
        } else
            r >>= 1;
    }
    return (int32_t)r;
}
static int32_t td_exp(int32_t x) { return (int32_t)exp2_neg((uint32_t)clamp(x, 0, 16 << 16)); }     /* 2^-x, x Q16 -> Q15 */

/* ================================================================ ce que les animations lisent */
static int16_t tox_snap[TOX_SCOPE] __attribute__((section(".pool")));      /* l'onde, figée pour l'image en cours */
static struct { int16_t x[44], y[44], vx[44], vy[44]; int16_t tx[260], ty[260], md[4]; uint16_t tn; int32_t rng; } tox_fx __attribute__((section(".pool")));
static struct { uint32_t w; int32_t z, len; } SC;       /* la fenêtre de l'onde dessinée */
static const void *tox_st;                              /* l'état de l'algo, voix la plus récente */
static int32_t tox_au(uint32_t k) { return clamp(tox_get(X_A + k), 0, 127); }
static int tox_run_is(void (*run)(void *, const alg_in_t *, int32_t *, uint32_t))
{
    return tox_pa.wave == SFX_ALGO && ALGS[tox_pa.alg % NELEM(ALGS)].run == run;
}
/* n périodes de l'onde, calées sur un passage par zéro */
static void tox_scope_at(int32_t n)
{
    int32_t per = tox.inc >> 8 ? (int32_t)(16777216u / (tox.inc >> 8)) : 200, z = 0;
    per = per > 900 ? 900 : per;
    SC.w = tox.sw;
    SC.len = per * n > 1500 ? 1500 : per * n;
#define SAT(i) tox_snap[(SC.w + (uint32_t)(i)) % TOX_SCOPE]
    while (z < (int32_t)TOX_SCOPE - 1 - SC.len - 2 && z < per + 2 && !(SAT(z) < 0 && SAT(z + 1) >= 0))
        z++;
    SC.z = z;
}
static int32_t tox_f(int32_t i, int32_t n) { return SAT(SC.z + i * SC.len / n); }      /* le point i sur n, Q15 */
static void tox_wave(int32_t x, int32_t y, int32_t w, int32_t h, int32_t n, uint32_t c)
{
    int32_t i;
    tox_scope_at(n);
    td_poly(c);
    for (i = 0; i < w; i++)
        td_to(x + i, y + h / 2 - (tox_f(i, w) * (h * 47 / 100) >> 15));
}
/* la courbe du filtre, sur w px, posée sur la ligne `base` ; 1,0 = u px. c : CUTOFF en Q8. d : distance à la coupure, Q8, 8 = toute la
 * largeur ; e^-x = 2^(-1,4427 x) */
static void tox_filter(int32_t t, int32_t c, int32_t r, int32_t x, int32_t base, int32_t w, int32_t u)
{
    int32_t i;
    td_poly(C_V1);
    for (i = 0; i <= w; i += 2) {
        int32_t d = i * 2048 / w - c * 8 / 127, d2 = d * d >> 8, a = d < 0 ? -d : d, b, q;
        int32_t pk = td_exp(d2 * clamp((768 + 3584 * r / 127) * 1477 / 1024, 0, 6300)) * r / 127 * 11 / 10;
        if (t == SFX_BP)
            b = td_exp(d2 * 332);
        else {
            q = td_exp(a * 1477);                       /* 1 / (1 + e^4d) */
            b = ((d > 0) == (t == SFX_LP) ? q : 32768) * 256 / ((32768 + q) >> 7);
        }
        q = b * 7 / 10 + pk * 55 / 100;
        td_to(x + i, base - ((q > 40960 ? 40960 : q) * u >> 15));
    }
}
/* les notes d'une composition qui défilent : n pas sur w px ; la hauteur, et la couleur selon la gauche ou la droite */
static void tox_roll(int32_t x, int32_t y, int32_t w, int32_t h, int32_t n)
{
    int32_t i, s = cmp_step;
    for (i = 0; i < n; i++)
        if (((s - n + i) & 3) == 0)
            td_box(x + i * w / n, y, 1, h, C_BEAT);
    for (i = 0; i < (int32_t)TOX_NEV; i++) {
        int32_t a = s - tox_ev[i].step, p = tox_ev[i].pan;
        if (!tox_ev[i].note || a < 0 || a >= n)
            continue;
        td_box(x + (n - 1 - a) * w / n, y + h - 4 - clamp(tox_ev[i].note - 24, 0, 72) * (h - 6) / 72, w / n - 1, 3,
               !a ? C_W : p > 128 ? C_ROSE : p < 128 ? C_V2L : C_V1);
    }
}

/* ================================================================ les animations de l'accueil, une par idée d'algo */
static void view_bars(int32_t x, int32_t y, int32_t w, int32_t h, int32_t n, int32_t gap)
{   /* n barres depuis le milieu ; gap = 0 : 16 tranches de couleurs alternées, coupées */
    int32_t i, v, c = y + h / 2;
    tox_scope_at(1);
    for (i = 0; i < n; i++) {
        v = tox_f(gap ? 2 * i + 1 : i, gap ? 2 * n : n) * (h * 47 / 100) >> 15;
        td_box(x + i * w / n, v > 0 ? c - v : c, w / n - gap, (v < 0 ? -v : v) + 1, (gap ? i : i * 16 / n) & 1 ? C_V1 : C_V2);
    }
    for (i = 0; !gap && i <= 16; i++)
        td_box(x + i * w / 16, y, 1, h, C_BG);
}
static void view_bits(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, k, b;
    tox_scope_at(2);
    for (i = 0; i < 56; i++) {
        b = (tox_f(i, 56) + 32768) >> 8;
        for (k = 0; k < 8; k++)
            td_box(x + i * w / 56, y + k * h / 8, w / 56 - 1, h / 8 - 1, (b >> (7 - k)) & 1 ? (k < 3 ? C_V1 : C_V2) : C_CELL);
    }
}
static void view_long(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, k, m;
    SC.w = tox.sw;
    for (i = 0; i < w; i++) {
        for (k = 0, m = 0; k < 9; k++) {
            int32_t a = SAT(i * 9 + k);
            a = a < 0 ? -a : a;
            m = a > m ? a : m;
        }
        m = m * (h * 48 / 100) >> 15;
        td_box(x + i, y + h / 2 - m, 1, m * 2 + 1, C_V1);
    }
}
static void view_points(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t n = clamp(3 + tox_au(2) / 10, 3, 15), i, px[17], py[17];
    const alg_gendyn_t *s = tox_run_is(alg_gendyn) ? tox_st : 0;
    td_poly(C_V1);
    for (i = 0; i <= n; i++) {
        px[i] = x + i * (w - 3) / n + 1;
        py[i] = y + h / 2 - ((s ? s->amp[i % n] : 0) * (h * 45 / 100) >> 15);
        td_to(px[i], py[i]);
    }
    for (i = 0; i <= n; i++)
        td_box(px[i] - 1, py[i] - 1, 4, 4, C_W);
}
static void view_partials(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const alg_addi_t *s = tox_run_is(alg_addi) ? tox_st : 0;
    int32_t a = tox_au(0), b = tox_au(1), k, e = 32767, f, q;
    int32_t step = s ? 9503 + b * 178 : b * 241;        /* Q15 par partiel : 0,29 + 0,69 B, ou 0,935 B */
    for (k = 0; k < 16; k++, e = (e * step) >> 15) {
        int32_t n = k + 1;
        /* la fréquence en harmoniques, Q8 */
        f = s ? n * 256 + ((a * a * n * n / 16129) * n) : 256 + k * (64 + a * 1016 / 127);
        if (f > 33 * 256)
            break;
        q = s ? (clamp(s->e[k] >> 12, 0, 4096) * e) >> 12 : e;
        q = td_sqrt((uint32_t)q << 15) * (h * 92 / 100) >> 15;
        td_box(x + ((f - 256) * (w - 4) >> 13), y + h - q, 4, q, k ? C_V1 : C_ROSE);
    }
    td_box(x, y + h, w, 1, C_LINE);
}
/* ACID, NOISE : l'onde brute, et devant elle le filtre qui la taille. La coupure suit l'enveloppe de la note, comme dans eng_sfx.c : LP et HP
 * s'ouvrent au-dessus de CUTOFF (+ 48 unités au plus), BP monte vers CUTOFF en partant de 36 unités plus bas. */
static void view_filter(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t t = tox_get(X_FTYPE), c = tox_get(X_CUT) << 8, e = tox_get(X_FENV);
    tox_wave(x, y, w, h, 2, C_V2);
    if (t == SFX_OFF)
        return;
    if (tox.tapv && t == SFX_BP)
        c -= (e * 72 * (4096 - (tox.tapv->s[0] >> 12))) >> 12;
    else if (tox.tapv)
        c += (e * 96 * (tox.tapv->s[0] >> 12)) >> 12;
    tox_filter(t, c, tox_get(X_RESO), x, y + h - 1, w, h * 3 / 4);
}
/* FM : en haut l'onde qui fait vibrer (RATIO : son nombre de tours ; INDEX, et son enveloppe : sa hauteur), en bas ce qui sort */
static void view_fm(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const sfx_part_t *pm = ENG_MEM(0);
    int32_t i, q = h * 2 / 5, k = tox.tapv ? pm->vx[(uint32_t)(tox.tapv - TT->v) % NVOICE].kprev : tox_pa.index * tox_pa.index * 10;
    uint32_t st = 0xFFFFFFFFu / (uint32_t)w * 2u / 16u * (SFX_RATIO_Q12[tox_pa.ratio & 15] >> 8);      /* 2 périodes de l'onde 1 */
    k = td_sqrt((uint32_t)clamp(k, 0, 161290) * 6656u);                                     /* INDEX^2 x 10 -> 0 .. 32767 */
    td_poly(C_ROSE);
    for (i = 0; i < w; i++)
        td_to(x + i, y + q / 2 - (((sine_i((uint32_t)i * st) >> 3) * (k >> 3) >> 9) * (q / 2 - 1) >> 15));
    td_box(x, y + q + 2, w, 1, C_OFF);
    tox_wave(x, y + q + 5, w, h - q - 5, 2, C_V1);
}
/* TERRAIN : le vrai relief sin(x + 9,3e-6 x 40000 sin y), vu sur 3 tours de large et 3 de haut, et la vraie orbite (alg_terrain.c) :
 * rayon, rapport vertical, décalage des deux phases, centre qui dérive. Seul le point blanc est ralenti. */
static void view_terrain(int32_t x, int32_t y, int32_t w, int32_t h)
{
    static const alg_terrain_t still;
    const alg_terrain_t *s = tox_run_is(alg_terrain) ? tox_st : &still;
    int32_t i, j, a = tox_au(0) * 4096 / 127, r = 3000 + (a * a >> 12) * 40, rx = r * (w * 16 / 3) >> 17, ry = r * (h * 16 / 3) >> 17;   /* 1/16 px */
    uint32_t m = 1u + (uint32_t)tox_au(1) / 26u, ph = s->p2 - m * s->p1, px = 0xFFFFFFFFu / (uint32_t)w * 3u, py = 0xFFFFFFFFu / (uint32_t)h * 3u, t;
    for (j = 0; j < h; j += 3) {
        uint32_t q = s->cx * 32u + (uint32_t)(sine_i(s->cy * 32u + (uint32_t)(j - h / 2) * py) * 40000);
        for (i = 0; i < w; i += 3) {
            int32_t z = sine_i(q + (uint32_t)(i - w / 2) * px) + 32768;
            td_box(x + i, y + j, 3, 3, td_rgb(20 + (34 * z >> 15), 6 + (8 * z >> 15), 32 + (42 * z >> 15)));
        }
    }
    td_poly(C_ROSE);
    for (i = 0; i <= 97; i++) {
        t = i < 97 ? (uint32_t)i * (0xFFFFFFFFu / 96u) : S.now * 1953000u;
        j = x + w / 2 + ((alg_cos(t) >> 3) * rx >> 16);
        int32_t v = y + h / 2 + ((sine_i(t * m + ph) >> 3) * ry >> 16);
        if (i < 97)
            td_to(j, v);
        else
            td_box(j - 2, v - 2, 5, 5, C_W);
    }
}
/* VPS : le chemin de lecture du sinus (alg_vps.c) : jusqu'à PLI, la phase monte à HAUTEUR (0,25 à 6,25 tours), puis elle rejoint 1 tour */
static void view_bend(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t d = h * (120 + tox_au(0) * 3856 / 127) >> 12, v = 1024 + tox_au(1) * 24576 / 127, m = v > 4096 ? v : 4096, e = h * 4096 / m;
    v = h * v / m;
    td_box(x, y, 1, h, C_LINE);
    td_box(x, y + h, h, 1, C_LINE);
    td_box(x, y + h - e, h, 1, C_OFF);                  /* 1 tour : une période du sinus */
    td_line(x, y + h, x + d, y + h - v, C_ROSE);
    td_line(x + d, y + h - v, x + h, y + h - e, C_ROSE);
    td_box(x + d - 2, y + h - v - 2, 5, 5, C_W);
    tox_wave(x + h + 12, y, w - h - 12, h, 1, C_V1);
}
static void view_bands(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, q;
    for (i = 0; i < 8; i++) {
        q = clamp(tox_run_is(alg_cross) && i < (int32_t)ALG_NBAND ? alg_cross_view[i] : 0, 0, 9000) * h / 9000;
        td_box(x + i * w / 8 + 2, y, w / 8 - 5, h, C_CELL);
        td_box(x + i * w / 8 + 2, y + h - q, w / 8 - 5, q, C_V1);
    }
}
static void view_register(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, v = tox_run_is(alg_rungler) ? ((const alg_rung_t *)tox_st)->reg : 0;
    for (i = 0; i < 8; i++)
        td_box(x + i * w / 8 + 3, y, w / 8 - 6, 20, (v >> (7 - i)) & 1 ? (i > 4 ? C_ROSE : C_V1) : C_OFF);
    tox_wave(x, y + 27, w, h - 27, 3, C_V1);
}
/* BANDES : les 4 modes de la matière. La hauteur est la vraie sortie de chaque passe-bande (sommet retenu, il redescend de 1/8 par image) ; le
 * nombre de ventres et la vitesse suivent le rapport du mode (ALG_BW_R), très au ralenti. */
static void view_modes(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const alg_band_t *s = tox_run_is(alg_band) ? tox_st : 0;
    int32_t k, i, m = tox_au(0) >> 5;
    for (k = 0; k < 4; k++) {
        int32_t r = ALG_BW_R[m][k], n = (r + 2048) >> 12, a, p = s && tox.tapv ? s->y1[k] : 0, q = s && tox.tapv ? s->y2[k] : 0;
        p = p < 0 ? -p : p;
        q = q < 0 ? -q : q;
        p = clamp(p > q ? p : q, 0, 32767);
        if (R.dry && S.pop == POP_NONE)
            tox_fx.md[k] = (int16_t)(p > tox_fx.md[k] * 7 / 8 ? p : tox_fx.md[k] * 7 / 8);
        /* plein à 1/8 de l'échelle, en racine : un mode bien plus faible se voit encore ; h / 9 px au plus */
        a = (sine_i(S.now * 17000u * (uint32_t)(r >> 4)) >> 3) * (td_sqrt((uint32_t)clamp(tox_fx.md[k] * 8, 0, 32767) << 15) * h / 9 >> 7) >> 12;    /* Q8 */
        td_poly(k ? C_V1 : C_ROSE);
        for (i = 0; i <= 56; i++)
            td_to(x + i * w / 56, y + (2 * k + 1) * h / 8 + (((sine_i((uint32_t)(i * n) * (0x80000000u / 56u)) >> 3) * a) >> 20));
    }
}
/* KARPLUS : la boucle de retard, fermée sur elle-même. Remplie de bruit au départ, elle passe devant la tête (le trait blanc) et s'use à
 * chaque tour. Chaque échantillon garde sa place dans la période : la forme ne tourne que de la lente rotation ajoutée ici. */
static void view_string(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const alg_ks_t *s = tox_run_is(alg_ks) && tox.tapv ? tox_st : 0;
    uint32_t p8 = 0xFFFFFFFFu / ((tox.inc >> 8) | 1u), i, t;
    int32_t v, cx = x + w / 2, cy = y + h / 2;
    while (p8 > (ALG_KN - 3u) << 8)
        p8 /= 2u;
    p8 = p8 < 512u ? 512u : p8;
    t = s ? ((s->w - 1u) << 8) % p8 * (0xFFFFFFFFu / p8) : 0u;
    t += S.now * 400000u;
    td_poly(C_V1);
    for (i = 0; i <= 128u; i++) {
        v = 32768 + (s ? s->d[(s->w - 1u - ((i & 127u) * p8 >> 15)) & (ALG_KN - 1u)] / 2 : 0);     /* le rayon : 1 +- 0,5 */
        td_to(cx + ((alg_cos(t - (i << 25)) >> 3) * ((v * w * 3 / 10) >> 15) >> 12), cy + ((sine_i(t - (i << 25)) >> 3) * ((v * h * 32 / 100) >> 15) >> 12));
    }
    td_box(cx - 1, y, 3, h * 3 / 10, C_W);
}
static void view_skin(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const alg_mesh_t *s = tox_run_is(alg_mesh) ? tox_st : 0;
    int32_t i, q = h / 8, r = q + 5, u;
    for (i = 0; i < 64; i++) {
        u = s ? clamp((s->u[s->cur & 1u][ALG_MW + 1u + (uint32_t)i % 8u + (uint32_t)i / 8u * ALG_MW] >> 8) * 256 / 500, -256, 256) : 0;
        td_box(x + w / 2 - r * 4 + (i & 7) * r, y + (i >> 3) * q, r - 1, q - 1,
               u > 0 ? td_rgb(30 + (173 * u >> 8), 10 * u >> 8, 40 + (205 * u >> 8)) : td_rgb(30 - (90 * u >> 8), 10, 40 - (170 * u >> 8)));
    }
}
static void view_grains(int32_t x, int32_t y, int32_t w, int32_t h)
{
    /* PHISEM : DENSITE = le nombre de grains ; ils sautent avec l'énergie de la secousse (alg_phisem.c), une par croche tant que la note tient */
    int32_t i, n, e = tox_run_is(alg_phisem) && tox.tapv ? ((const alg_phisem_t *)tox_st)->e / 4 : 0, ng = 6 + tox_au(0) * 38 / 127;
    if (R.dry && S.pop == POP_NONE)                     /* le mouvement : une fois par image ; positions et vitesses Q12 */
        for (n = clamp((int32_t)S.dt / 16, 1, 4); n; n--)
            for (i = 0; i < 44; i++) {
                int32_t px = tox_fx.x[i], py = tox_fx.y[i], vx = tox_fx.vx[i], vy = tox_fx.vy[i];
                uint32_t q = noise32(&tox_fx.rng);
                if ((int32_t)(q & 0xFFFFu) < e) {
                    vx = (int32_t)((q >> 16) & 511u) - 256;
                    vy = -(int32_t)((q >> 25) * 4u);
                }
                vy += 33;
                px += vx;
                py += vy;
                if (py > 4096) { py = 4096; vy = -vy * 3 / 10; vx = vx * 7 / 10; }
                if (py < 0) { py = 0; vy = -vy / 2; }
                if (px < 0 || px > 4096) { vx = -vx; px = clamp(px, 0, 4096); }
                tox_fx.x[i] = (int16_t)px;
                tox_fx.y[i] = (int16_t)py;
                tox_fx.vx[i] = (int16_t)vx;
                tox_fx.vy[i] = (int16_t)vy;
            }
    for (i = 0; i < ng; i++)
        td_box(x + 30 + (tox_fx.x[i] * (w - 64) >> 12), y + (tox_fx.y[i] * (h - 4) >> 12), 3, 3, tox_fx.y[i] < 3686 ? C_ROSE : C_V2);
    td_box(x + 26, y, 1, h, C_LINE);
    td_box(x + w - 28, y, 1, h, C_LINE);
    td_box(x + 26, y + h, w - 53, 1, C_LINE);
}
static void view_divs(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, on = tox_run_is(alg_sub);
    char t[8] = "/";
    for (i = 0; i < 6 && i < (int32_t)ALG_NSUB; i++) {
        int32_t d = on ? clamp(alg_sub_view[i * 2], 0, 99) : 0, a = on ? alg_sub_view[i * 2 + 1] : 0;
        d = d ? d : i + 1;
        if (a <= 204)
            continue;
        td_box(x, y + i * h / 6, (w - 40) / d, h / 6 - 3, a > 2867 ? C_V1 : C_MID);
        tox_dec(t + 1, d, 0);
        td_text(t, x + (w - 40) / d + 5, y + i * h / 6 + 8, 8, C_W, 0);
    }
}
static void view_butterfly(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, n;
    if (R.dry && S.pop == POP_NONE) {
        i = tox_fx.tn++ % 260u;
        tox_fx.tx[i] = (int16_t)(x + w / 2 + (alg_lz.x >> 12) * (w * 4 / 10) / 5500);
        tox_fx.ty[i] = (int16_t)(y + h - (alg_lz.z >> 12) * h / 12500);
        if (tox_fx.tn >= 520u)
            tox_fx.tn -= 260u;
    }
    n = tox_fx.tn < 260 ? tox_fx.tn : 260;
    for (i = 1; i < n; i++) {
        uint32_t a = (uint32_t)(tox_fx.tn - n + i - 1) % 260u, b = (a + 1u) % 260u;
        td_line(tox_fx.tx[a], tox_fx.ty[a], tox_fx.tx[b], tox_fx.ty[b], i + 260 - n > 200 ? C_V1 : i + 260 - n > 90 ? C_V2 : C_LINE);
    }
    if (n) {
        i = (tox_fx.tn + 259) % 260;
        td_box(tox_fx.tx[i] - 2, tox_fx.ty[i] - 2, 5, 5, C_W);
    }
}
static void view_cells(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const int16_t *a = alg_len.g[alg_len.cur & 1u];
    int32_t i;
    for (i = 0; i < ALG_LN * ALG_LN; i++) {
        int32_t u = a[i], cx = i % ALG_LN, cy = i / ALG_LN;     /* Q12 */
        if (u >= 246)
            td_box(x + cx * w / ALG_LN, y + cy * h / ALG_LN, w / ALG_LN + 1, h / ALG_LN,
                   td_rgb(20 + (190 * u >> 12), ((u * u >> 12) * 70) >> 12, 30 + (220 * u >> 12)));
    }
}
static void view_markov(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i;
    char t[8];
    tox_roll(x, y, w - 64, h, 40);
    for (i = 0; i < 3; i++) {                           /* les 3 dernières notes (degrés) : sa mémoire */
        int32_t d = cmp_mk.hist[2 - i];
        td_box(x + w - 52, y + i * h / 3, 46, h / 3 - 4, i == 2 ? C_V1 : C_OFF);
        if (d == CMP_REST)
            str_cpy(t, "-", sizeof t);
        else
            tox_dec(t, d, 0);
        td_text(t, x + w - 29, y + 17 + i * h / 3, 16, C_W, 1);
    }
}
static void view_lsys(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, px = x, len = cmp_ls.len, pos = cmp_ls.pos;
    tox_roll(x, y, w, h - 22, 56);
    for (i = 0; len > 0 && i < 40 && px < x + w - 10; i++) {
        char t[2] = {cmp_ls.s[0][(uint32_t)(pos + i) % (uint32_t)len], 0};
        td_text(t, px, y + h, 16, i ? C_DIM : C_ROSE, 0);
        px += td_w(t, 16) + 2;
    }
}
static void view_walk(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, s = cmp_step, last = -9999, px = 0, py = 0, on = 0;
    for (i = 0; i <= (int32_t)TOX_NEV; i++) {           /* du plus ancien au plus récent ; la dernière va jusqu'au bord */
        uint32_t k = (tox.nev + (uint32_t)i) % TOX_NEV;
        int32_t end = i == (int32_t)TOX_NEV, st = tox_ev[k].step, X;
        if (!end && (tox_ev[k].note <= 30 || s - st > 64 || s < st || st == last))
            continue;
        X = end ? x + w : x + w - (s - st) * w / 64;
        if (on && X > px) {
            td_box(px, py, X - px, 3, end ? C_W : C_V1);
            td_box(px, py, 1, y + h - py, C_OFF);
        }
        last = st;
        px = X;
        py = y + h - 4 - clamp(tox_ev[k].note - 36, 0, 22) * h / 24;
        on = 1;
    }
    td_box(x, y + h, w, 2, C_V2);
}
static void view_birds(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i;
    td_box(x + w / 2, y, 1, h, C_OFF);
    for (i = 0; i < 6; i++) {
        int32_t X = x + (clamp(cmp_bo.bx[i], 0, 65535) * (w - 10) >> 16), Y = y + h - 8 - (clamp(cmp_bo.by[i], 0, 65535) * (h - 10) >> 16);
        int32_t f = (S.now / 120u) & 1u ? 0 : 4;
        uint32_t c = X > x + w / 2 ? C_ROSE : C_V2L;
        td_line(X, Y + f, X + 5, Y + 2, c);
        td_line(X + 5, Y + 2, X + 10, Y + f, c);
        td_box(X + 4, Y + 2, 3, 3, C_W);
    }
}
static void view_grid(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t i, j, s = (cmp_step + 15) & 15;
    for (i = 0; i < 8; i++)
        for (j = 0; j < 16; j++)
            td_box(x + j * w / 16, y + i * h / 8, w / 16 - 2, h / 8 - 1,
                   (cmp_ce.g[i] >> j) & 1 ? (j == s ? C_W : C_V1) : j == s ? C_LINE : C_CELL);
}
static void view_circles(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t t, i;
    for (t = 0; t < 3; t++) {
        int32_t n = clamp(cmp_eu[t].n, 0, 16), k = cmp_eu[t].k, now = cmp_eu[t].i, X = x + w * (2 * t + 1) / 6, Y = y + h / 2;
        char b[12], *o;
        n = n ? n : 8;
        for (i = 0; i < n; i++) {
            uint32_t a = (uint32_t)i * (0xFFFFFFFFu / (uint32_t)n);
            int32_t hit = i * k % n < k, q = i == now ? 7 : hit ? 5 : 2;
            td_dot(X * 256 + (sine_i(a) * 32 >> 7), Y * 256 - (sine_i(a + 0x40000000u) * 32 >> 7), q, i == now ? C_W : hit ? C_V1 : C_MID);
        }
        o = tox_dec(b, k, 0);
        *o++ = '/';
        tox_dec(o, n, 0);
        td_text(b, X, Y + 5, 16, C_DIM, 1);
    }
}
static void view_morse(int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t q, i, n;
    for (q = 0; q < 3; q++)
        for (i = 0; i < 32; i++)
            if ((n = (cmp_mo.n >> q) - 16 + i) >= 0)
                td_box(x + i * w / 32, y + q * h / 3, w / 32 - 1, h / 3 - 4, i == 16 ? C_W : cmp_parity((uint32_t)n) ? C_V1 : C_OFF);
}
static void tox_view(uint32_t v, int32_t x, int32_t y, int32_t w, int32_t h)
{
    switch (v) {
    case TV_WAVE: td_line(x, y + h / 2, x + w, y + h / 2, C_OFF); tox_wave(x, y, w, h, 2, C_V1); break;
    case TV_SLICES: view_bars(x, y, w, h, w, 0); break;
    case TV_STEPS: view_bars(x, y, w, h, 16, 1); break;
    case TV_BITS: view_bits(x, y, w, h); break;
    case TV_LONG: view_long(x, y, w, h); break;
    case TV_POINTS: view_points(x, y, w, h); break;
    case TV_PARTIALS: view_partials(x, y, w, h); break;
    case TV_TERRAIN: view_terrain(x, y, w, h); break;
    case TV_BEND: view_bend(x, y, w, h); break;
    case TV_BANDS: view_bands(x, y, w, h); break;
    case TV_REGISTER: view_register(x, y, w, h); break;
    case TV_MODES: view_modes(x, y, w, h); break;
    case TV_STRING: view_string(x, y, w, h); break;
    case TV_SKIN: view_skin(x, y, w, h); break;
    case TV_GRAINS: view_grains(x, y, w, h); break;
    case TV_DIVS: view_divs(x, y, w, h); break;
    case TV_BUTTERFLY: view_butterfly(x, y, w, h); break;
    case TV_CELLS: view_cells(x, y, w, h); break;
    case TV_MARKOV: view_markov(x, y, w, h); break;
    case TV_LSYS: view_lsys(x, y, w, h); break;
    case TV_WALK: view_walk(x, y, w, h); break;
    case TV_BIRDS: view_birds(x, y, w, h); break;
    case TV_GRID: view_grid(x, y, w, h); break;
    case TV_CIRCLES: view_circles(x, y, w, h); break;
    case TV_FILTER: view_filter(x, y, w, h); break;
    case TV_FM: view_fm(x, y, w, h); break;
    case TV_MORSE: view_morse(x, y, w, h); break;
    default: break;
    }
}

/* ================================================================ les textes */
static int tox_free(void) { return tox_isc() && S.cp < 0; }     /* une composition sur le timbre d'avant : LIBRE */
static char *tox_two(char *o, int32_t v)                /* au moins 2 chiffres */
{
    if (v < 10)
        *o++ = '0';
    return tox_dec(o, v, 0);
}
static const char *tox_pname(int32_t i)                 /* le nom du preset i de l'algo choisi */
{
    static tox_pr_t r;
    if (tox_isc())
        return TOX_COWN[TOX_ALGOS[S.sel].own + i].name;
    tox_find(S.ti, i, &r);
    return r.name;
}
static int32_t tox_ncur(void) { return tox_isc() ? TOX_ALGOS[S.sel].nown : tox_count(S.ti); }
static void tox_nname(char *o, int32_t i)               /* « 07 NOM » */
{
    o = tox_two(o, i + 1);
    *o++ = ' ';
    str_cpy(o, tox_pname(i), 16);
}
static void tox_fam(char *o)                            /* « TIMBRE - NUMERIQUE » */
{
    str_cpy(o, tox_isc() ? "COMPO - " : "TIMBRE - ", 40);
    str_cpy(o + str_len(o), TOX_ALGOS[S.sel].fam, 20);
}
static void tox_value(uint32_t id, char *o)             /* la valeur d'un réglage, écrite */
{
    int32_t v = tox_get(id);
    static const char *const nn[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (id <= X_C && tox_abc(id) == -2 && tox_pr.nat == 2u) {     /* RATIO de FM : le vrai rapport */
        str_cpy(o, N_SFX_RATIO[tox_pa.ratio & 15], 16);
        return;
    }
    if (TX[id].names) {
        str_cpy(o, TX[id].names[clamp(v, 0, TX[id].hi)], 16);
        return;
    }
    switch (TX[id].fmt) {
    case F_SGN: tox_dec(o, v, 1); break;
    case F_FINE: tox_dec(o, v - 64, 1); break;
    case F_PC:
        o = tox_dec(o, v, 0);
        str_cpy(o, "%", 2);
        break;
    case F_LENS: tox_dec(o, 8 << v, 0); break;
    case F_STEPN: tox_dec(o, v + 1, 0); break;
    case F_NOTES:
        if (v < 0) {
            str_cpy(o, "--", 4);
            break;
        }
        str_cpy(o, nn[v % 12], 4);
        tox_dec(o + str_len(o), v / 12 - 1, 0);
        break;
    case F_CMP: str_cpy(o, v ? TOX_ALGOS[TOX_NT + v - 1].name : "OFF", 16); break;
    default: tox_dec(o, v, 0); break;
    }
}

/* ================================================================ l'accueil */
/* le dessin (72 px) et le texte forment un bloc, centré entre l'en-tête et les presets : le vide est le même au-dessus et au-dessous, que le
 * texte ait 2 ou 3 lignes. Rend le haut du dessin */
enum { HOME_Y0 = 36, HOME_Y1 = 202, HOME_VH = 72, HOME_GAP = 14, HOME_LEAD = 17 };
static int32_t home_top(void)
{
    int32_t n = td_wrap(TOX_ALGOS[S.sel].text, 0, 0, 224, 16, HOME_LEAD, 0, 0, 0);
    n = n > 4 ? 4 : n;
    return HOME_Y0 + (HOME_Y1 - HOME_Y0 - (HOME_VH + HOME_GAP + 10 + (n - 1) * HOME_LEAD)) / 2;   /* (10 : une capitale en 16 px) */
}
static void home_head(void)
{
    const tox_algo_t *a = &TOX_ALGOS[S.sel];
    int32_t c = tox_comp();
    char t[40];
    td_text(a->name, 8, 19, 16, C_V1, 0);
    str_cpy(t, song.g[G_CLOCK] ? N_CLOCK[song.g[G_CLOCK] == 1 ? 1 : 2] : "", 8);      /* « USB 128 BPM » : le tempo vient de l'horloge externe */
    if (*t)
        str_cpy(t + 3, " ", 2);
    str_cpy(tox_dec(t + str_len(t), song.g[G_BPM], 0), " BPM", 8);
    td_text(t, 232, 12, 8, C_DIM, 2);
    tox_fam(t);
    td_text(t, 8, 31, 8, C_ROSE, 0);
    if (tox_isc() || c >= 0) {                          /* ce qui joue avec : le timbre, ou la composition */
        str_cpy(t, "+ ", 4);
        str_cpy(t + 2, TOX_ALGOS[tox_isc() ? S.ti : TOX_NT + c].name, 16);
        td_text(t, 232, 31, 8, C_W, 2);
    } else {
        str_cpy(tox_two(t, S.sel + 1), "/34", 4);
        td_text(t, 232, 31, 8, C_V1, 2);
    }
}
static void home_text(void) { td_wrap(TOX_ALGOS[S.sel].text, 8, home_top() + HOME_VH + HOME_GAP + 10, 224, 16, HOME_LEAD, 4, C_W, 0); }
static void home_foot(void)                             /* le preset choisi, et le suivant qui monte */
{
    int32_t i = tox_cur(), n = tox_ncur(), o = S.slide * 17 / 256, w, fr = tox_free();
    char t[24];
    tox_pr_t r;
    td_box(8, 203, 224, 1, C_V2);
    if (fr)
        str_cpy(t, "LIBRE", sizeof t);
    else
        tox_nname(t, i);
    w = td_w(t, 16);
    if (o > -17)
        td_text(t, 120, 219 + o, 16, C_W, 1);
    if (!o) {
        td_text("{", 112 - w / 2, 219, 16, C_V1, 2);
        td_text("}", 128 + w / 2, 219, 16, C_V1, 0);
    }
    if (!tox_isc()) {
        tox_find(S.ti, i, &r);
        if (r.common)                                   /* un preset commun à plusieurs algos */
            td_box(146 + w / 2, 212 + o, 4, 4, C_ROSE);
    }
    if (n > 1 || fr) {
        tox_nname(t, fr ? 0 : (i + 1) % n);
        td_text(t, 120, 236 + o, 16, C_GLOW, 1);
    }
}

/* ================================================================ les pages : le haut, ce que le réglage fait au son */
static void tox_phrase(const char *s)                   /* en 16 px si elle tient sur 2 lignes, sinon en 8 */
{
    if (td_wrap(s, 0, 0, 224, 16, 17, 0, 0, 0) < 3)
        td_wrap(s, 8, 63, 224, 16, 17, 2, C_W, 0);
    else
        td_wrap(s, 8, 60, 224, 8, 11, 4, C_W, 0);
}
static void top_name(const tox_algo_t *a, int with)     /* with : « + » le timbre avec lequel la composition joue */
{
    char t[24] = "+ ";
    td_text(a->name, 8, 44, 24, C_V1, 0);
    str_cpy(t + 2, TOX_ALGOS[S.ti].name, 16);
    td_text(with ? t : a->fam, 232, 41, 8, with ? C_W : C_ROSE, 2);
    tox_phrase(a->phrase);
}
/* la courbe de MOD entre 0 et 1 (Q12), SHAPE la creuse ou la gonfle (eng_sfx.c) */
static int32_t mod_curve(int32_t v, int32_t sh)
{
    int32_t q = v * v >> 12, r = 4096 - ((4096 - v) * (4096 - v) >> 12);
    return sh < 64 ? (q * (64 - sh) + v * sh) >> 6 : (v * (127 - sh) + r * (sh - 64)) / 63;
}
static void top_mod(void)
{
    int32_t t = tox_get(X_MTYPE), a = tox_get(X_MAMT), sp = tox_get(X_MSPEED), sh = tox_get(X_MSHAPE), i, f, d, w;
    td_poly(C_V1);
    for (i = 0; i <= 224; i += 2) {
        d = mod_curve(clamp(4096 - (i * 4096 / 224) * (76 + sp * 5) / 127, 0, 4096), sh);
        w = i * (127 + sp * 7) / 127;                   /* tours x 224 */
        switch (t) {
        case 1: f = d; break;
        case 2: case 5: f = 4096 - d; break;
        case 3: f = (32768 - sine_i((uint32_t)w * TURN(1, 224) + 0x40000000u)) >> 4; break;
        case 4: f = (w * 2 / 224) * 7919 % 13 * 4096 / 13; break;
        case 6: f = (32768 - sine_i((uint32_t)w * TURN(1, 448) + 0x40000000u)) >> 4; break;
        default: f = 0; break;
        }
        td_to(8 + i, 76 - (f * a / 127 * 48 >> 12));
    }
    td_box(8, 77, 224, 1, C_OFF);
}
static void top_mix(void)
{
    static const uint8_t id[4] = {X_OSC, X_NOISE, X_RING, X_ROUGH};
    int32_t i, k;
    for (i = 0; i < 4; i++) {
        int32_t y = 26 + i * 15, v = tox_get(id[i]);
        td_text(TX[id[i]].label, 8, y + 7, 8, C_W, 0);
        td_box(48, y, 184, 8, C_OFF);
        for (k = 0; k * 127 < 184 * v; k += 4)
            td_box(48 + k, y, 3, 8, td_grad(k * 256 / 184));
    }
}
static void top_filt(void)
{
    int32_t t = tox_get(X_FTYPE), c = tox_get(X_CUT), r = tox_get(X_RESO);
    if (t == SFX_OFF) {
        td_text("SANS FILTRE : L'ALGO NU", 120, 50, 8, C_DIM, 1);
        td_box(8, 60, 224, 1, C_V1);
        return;
    }
    td_box(8, 77, 224, 1, C_OFF);
    tox_filter(t, c << 8, r, 8, 76, 224, 40);
}
static void top_env(void)
{
#define EQ(id) (6 + tox_get(id) * 48 / 127)
    int32_t s = 80 - tox_get(X_SUS) * 52 / 127, x = 8 + EQ(X_ATK), y = x + EQ(X_DEC), r = EQ(X_REL), z = 226 - r > y + 10 ? 226 - r : y + 10;
#undef EQ
    td_poly(C_V1);
    td_to(8, 80);
    td_to(x, 26);
    td_to(y, s);
    td_to(z, s);
    td_to(z + r > 232 ? 232 : z + r, 80);
    td_box(x - 2, 24, 5, 5, C_W);
    td_box(y - 2, s - 2, 5, 5, C_W);
    td_box(z - 2, s - 2, 5, 5, C_W);
    td_box(8, 81, 224, 1, C_OFF);
}
static void top_lfo(void)
{
    static const char *const lo[3] = {"GRAVE", "FERME", "GAUCHE"}, *const hi[3] = {"AIGU", "OUVERT", "DROITE"};
    int32_t w = tox_get(X_LWAVE), dp = tox_get(X_LDEPTH), n = 127 + tox_get(X_LRATE) * 7, i, v, d = clamp(tox_get(X_LDEST), 0, 2);
    td_box(8, 52, 224, 1, C_OFF);
    td_poly(C_V1);
    for (i = 0; i <= 224; i += 2) {
        uint32_t u = (uint32_t)(i * n) * 256u / (224u * 127u) * 256u + S.now % 10000000u * 65536u / 1000u * 3u / 10u;      /* tours, Q16 */
        int32_t p = (int32_t)(u & 0xFFFFu);
        switch (w) {
        case 0: v = sine_i(u << 16); break;
        case 1: v = 32767 - 2 * (p > 32768 ? p - 32768 : 32768 - p); break;
        case 2: v = 32767 - p; break;
        case 3: v = p < 32768 ? 32767 : -32767; break;
        default: v = (int32_t)((u >> 16) % 1000u * 7919u % 17u) * 32767 * 2 / 17 - 32767; break;
        }
        td_to(8 + i, 52 - ((v * 25 >> 8) * dp / 127 >> 7));
    }
    td_text(lo[d], 8, 88, 8, C_DIM, 0);
    td_text(hi[d], 232, 88, 8, C_DIM, 2);
}
static void top_fx(void)
{
    static const uint8_t id[4] = {X_DRIVE, X_CRUSH, X_DELAY, X_REVERB};
    int32_t i;
    for (i = 0; i < 4; i++) {
        int32_t x = 8 + i * 58, v = tox_get(id[i]);
        td_box(x, 34, 50, 36, v ? C_V2 : C_LINE);
        td_box(x + 1, 35, 48, 34, C_BG);
        if (v)
            td_box(x + 1, 69 - v * 33 / 127, 48, v * 33 / 127, C_OFF);
        td_text(TX[id[i]].label, x + 25, 55, 8, v ? C_W : C_DIM, 1);
        if (i < 3)
            td_box(x + 51, 51, 6, 2, C_MID);
    }
}
static void top_slice(void)
{
    static const uint16_t pat[16] = {0x5555, 0xB6DB, 0x5249, 0xB777, 0x6D6D, 0x0F0F, 0x1111, 0x54A5, 0x5333, 0xA929, 0xAAFF, 0xD501, 0xAAAA,
                                     0xAB6B, 0xBB5D, 0x7597};
    int32_t i, p = pat[(tox_get(X_SLPAT) - 1) & 15], on = tox_get(X_SLMODE);
    for (i = 0; i < 16; i++)
        if ((p >> i) & 1)
            td_box(9 + i * 14, 30, 11, 44, on ? C_V1 : C_MID);
        else
            td_box(9 + i * 14, 63, 11, 11, C_OFF);
    if (!on)
        td_text("OFF", 232, 92, 8, C_DIM, 2);
}
static void top_prst(void)
{
    int32_t i, s = tox_get(X_SPREAD), poly = tox_get(X_VMODE);
    td_text(tox_free() ? "LIBRE" : tox_pname(tox_cur()), 8, 44, 24, C_W, 0);
    td_text("L", 8, 82, 8, C_DIM, 0);
    td_text("R", 232, 82, 8, C_DIM, 2);
    td_box(20, 78, 200, 1, C_OFF);
    for (i = 0; i < 8; i++)
        td_box(120 + (i & 1 ? 1 : -1) * s * 96 / 127 - 5 + (i >> 1) * 2, 74 - (i >> 1) * 3, 5, 5,
               TT->v[i].active ? C_W : poly || !i ? C_V1 : C_OFF);
}
static void top_arp(void)
{
    int32_t m = tox_get(X_AMODE), o = tox_get(X_AOCT), n = 4 * o, gt = tox_get(X_AGATE), i, sp = 2 * n - 2;
    if (!m) {
        td_text("OFF", 120, 56, 16, C_DIM, 1);
        return;
    }
    for (i = 0; i < 16; i++) {
        int32_t ud = i % sp < n ? i % sp : sp - i % sp, k;
        k = m == 2 ? n - 1 - i % n : m == 3 ? ud : m == 7 ? n - 1 - ud : m == 4 || m == 13 ? (i * 7 + 3) % n : m == 6 ? 0 : i % n;
        td_box(8 + i * 14, 74 - k * 46 / n, 12 * gt / 100 + 1, 4, C_V1);
    }
    for (i = 1; i < o; i++)
        for (m = 8; m < 232; m += 6)
            td_box(m, 76 - i * 46 / o, 2, 1, C_MID);
}
static void top_compo(void)
{
    char t[72];
    if (tox.cmp) {
        top_name(&TOX_ALGOS[TOX_NT + tox.cmp - 1u], 1);
        return;
    }
    td_text("OFF", 8, 44, 24, C_DIM, 0);
    str_cpy(t, "Une composition joue avec le timbre en cours : ", sizeof t);
    str_cpy(t + str_len(t), TOX_ALGOS[S.ti].name, 16);
    tox_phrase(t);
}
/* le pas qui joue, -1 à l'arrêt ou pendant une composition */
static int32_t tox_playhead(void) { return song.playing && !tox.cmp && TT->seq_pos < 0x7FFFFFFFu ? TT->seq_idx % (int32_t)tox_len() : -1; }
static int32_t step_bank(void) { int32_t p = tox_playhead(); return (p >= 0 ? p : S.cur) & ~15; }
static void top_step(void)
{
    int32_t i, now = tox_playhead(), b = step_bank(), len = (int32_t)tox_len(), lo = 60, hi, k;
    for (i = 0; i < (int32_t)NSTEP; i++)
        if (tox_note_at((uint32_t)i) && TT->step[i].note[0] < lo)
            lo = TT->step[i].note[0];
    for (i = 0, hi = lo + 12; i < (int32_t)NSTEP; i++)
        if (tox_note_at((uint32_t)i) && TT->step[i].note[0] > hi)
            hi = TT->step[i].note[0];
    for (i = 0; i < 16; i++) {
        if (b + i == now)
            td_box(8 + i * 14, 28, 13, 62, C_OFF);
        if (!(i & 3))
            td_box(8 + i * 14, 28, 1, 62, C_LINE);
        if (b + i >= len)
            td_box(11 + i * 14, 58, 7, 1, C_OFF);
    }
    for (i = 0; i < 16; i++) {
        const step_t *s = &TT->step[b + i];
        int32_t x = 8 + i * 14, l, h, y;
        if (!tox_note_at((uint32_t)(b + i)))
            continue;
        l = (int32_t)tox_long((uint32_t)(b + i));
        h = s->flags & SF_ACCENT ? 7 : 4;
        y = 86 - (s->note[0] - lo) * 54 / (hi - lo);
        td_box(x + 1, y - h / 2, (l < 16 - i ? l : 16 - i) * 14 - 3, h, now >= b + i && now < b + i + l ? C_W : C_V1);
        for (k = 0; (s->flags & SF_SLIDE) && k < 4; k++)
            td_box(x + l * 14 + k * 3 - 2, y, 1, 2, C_DIM);
    }
    if (S.cur >= b && S.cur < b + 16)
        td_box(8 + (S.cur - b) * 14, 92, 12, 3, C_V1);
}
static void top_seq(void)
{
    int32_t i, now = tox_playhead(), len = (int32_t)tox_len();
    for (i = 0; i < (int32_t)NSTEP; i++) {
        int32_t x = 9 + (i & 15) * 14, y = 23 + (i >> 4) * 17;
        if (i >= len) {
            td_box(x, y, 11, 13, C_OFF);
            td_box(x + 1, y + 1, 9, 11, C_BG);
        } else
            td_box(x, y, 11, 13, i == now ? C_W : tox_note_at((uint32_t)i) ? C_V1 : TT->step[i].time == ST_TIE ? C_V2 : C_OFF);
    }
}
static void page_top(void)
{
    uint32_t i, id, n = tox_items(S.page);
    char t[20];
    switch (S.page) {
    case PG_ALGO: top_name(&TOX_ALGOS[S.sel], tox_isc()); break;
    case PG_MOD: top_mod(); break;
    case PG_MIX: top_mix(); break;
    case PG_FILT: top_filt(); break;
    case PG_ENV: top_env(); break;
    case PG_LFO: top_lfo(); break;
    case PG_FX: top_fx(); break;
    case PG_SLICE: top_slice(); break;
    case PG_PRST: top_prst(); break;
    case PG_ARP: top_arp(); break;
    case PG_COMPO: top_compo(); break;
    case PG_STEP: top_step(); break;
    default: top_seq(); break;
    }
    for (i = 4; i < n; i++) {                           /* les réglages de SELECT + ALGORITHM */
        int32_t x = 8 + ((int32_t)i - 4) * 76, w;
        id = tox_item(S.page, i);
        w = td_w(TX[id].label, 8);
        td_text(TX[id].label, x, 98, 8, S.foc == i ? C_ROSE : C_GLOW, 0);
        if (S.foc == i)
            td_box(x, 101, w, 1, C_ROSE);
        tox_value(id, t);
        td_text(t, x + w + 5, 98, 8, C_W, 0);
    }
}
static void page_tabs(void)
{
    uint32_t g = TPG[S.page].grp, i;
    int32_t x = 8, w, len, b;
    for (i = 0; i < TGRP_N[g]; i++) {
        uint32_t p = TGRP[g][i], on = p == S.page || (p == PG_FX && S.page == PG_SLICE);
        const char *l = TPG[on ? S.page : p].tab;
        w = td_w(l, 8);
        td_text(l, x, 11, 8, on ? C_W : C_V1, 0);
        if (on)
            td_box(x, 14, w, 1, C_ROSE);
        x += w + (g ? 12 : 8);
    }
    if (S.page == PG_STEP)                              /* les 4 pages de 16 pas */
        for (i = 0, len = (int32_t)tox_len(), b = step_bank(); i < 4u; i++)
            td_box(118 + (int32_t)i * 11, 6, 8, 4, (int32_t)i * 16 >= len ? C_OFF : (int32_t)i * 16 == b ? C_V1 : C_V2);
    if (g && !(song.rec && (S.now / 250u & 1u))) {      /* REC clignote */
        uint32_t c = song.rec || song.playing ? C_V1 : C_LINE;
        td_box(190, 2, 42, 12, c);
        td_box(191, 3, 40, 10, C_BG);
        if (song.rec)
            td_box(194, 6, 5, 5, c);
        else if (song.playing)
            for (i = 0; i < 4u; i++)
                td_box(195 + (int32_t)i, 5 + (int32_t)i, 1, 7 - (int32_t)i * 2, c);
        else
            td_box(195, 6, 5, 5, C_DIM);
        td_text(song.rec ? "REC" : song.playing ? "PLAY" : "STOP", 203, 11, 8, song.rec || song.playing ? C_W : C_DIM, 0);
    }
}
static void page_pot(uint32_t k)
{
    uint32_t id = tox_item(S.page, k), on = S.foc == k;
    int32_t xq = 31 * 256 + (int32_t)k * 15232, yq = 143 * 256, x = xq >> 8, lo = TX[id].lo, hi = TX[id].hi, i, w;
    int32_t fr = (clamp(tox_get(id), lo, hi) - lo) * 256 / (hi - lo), two = lo < -1;
    const char *l = tox_label(id);
    char t[20];
    uint32_t a;
    w = td_w(l, 8);
    td_text(l, x, 113, 8, on ? C_ROSE : C_W, 1);
    if (on)
        td_box(x - w / 2, 116, w, 1, C_ROSE);
    /* l'anneau : 4,7 radians (0,748 tour) à partir de -2,35 */
#define PA0 (0u - TURN(374, 1000))
#define PSP (TURN(748, 1000) >> 8)                      /* par 1/256 de course */
    for (i = 0; i <= 60; i++) {
        int32_t u = i * 256 / 60, in = two ? u >= (fr < 128 ? fr : 128) && u <= (fr > 128 ? fr : 128) : u <= fr;
        a = PA0 + (uint32_t)u * PSP;
        td_dot(xq + (sine_i(a) * 20 >> 7), yq - (sine_i(a + 0x40000000u) * 20 >> 7), 4, in ? td_grad(two ? 256 : fr ? u * 256 / fr : 0) : C_OFF);
    }
    for (i = 0; i < 40; i++) {
        a = (uint32_t)i * TURN(1, 40);
        td_dot(xq + (sine_i(a) * 12 >> 7), yq - (sine_i(a + 0x40000000u) * 12 >> 7), 1, on ? C_ROSE : C_V2);
    }
    a = PA0 + (uint32_t)fr * PSP;
    td_line((xq + (sine_i(a) * 3 >> 7)) >> 8, (yq - (sine_i(a + 0x40000000u) * 3 >> 7)) >> 8, (xq + (sine_i(a) * 11 >> 7)) >> 8,
            (yq - (sine_i(a + 0x40000000u) * 11 >> 7)) >> 8, C_W);
#undef PA0
#undef PSP
    tox_value(id, t);
    if (td_w(t, 16) > 58)
        td_text(t, x, 184, 8, C_W, 1);
    else
        td_text(t, x, 187, 16, C_W, 1);
}
static void page_foot(void)
{
    uint32_t g = TPG[S.page].grp, i;
    char t[12];
    td_box(0, 208, 240, 1, C_V2);
    if (tox_free())
        str_cpy(t, "--", sizeof t);
    else
        tox_two(t, tox_cur() + 1);
    td_text(t, 8, 229, 16, C_V1, 0);
    td_text(tox_free() ? "LIBRE" : tox_pname(tox_cur()), 14 + td_w(t, 16), 229, 16, C_W, 0);
    for (i = 0; i < TGRP_N[g] && TGRP[g][i] != (S.page == PG_SLICE ? PG_FX : S.page); i++)
        ;
    str_cpy(tox_dec(t, (int32_t)i + 1, 0), g ? "/2" : "/8", 4);
    td_text(t, 232, 229, 8, C_DIM, 2);
    td_text(TOX_ALGOS[S.sel].name, 214, 229, 16, C_ROSE, 2);       /* (le plus long couple preset + algo finit à 188 px sur 206) */
}

/* ================================================================ les pop-ups, par-dessus */
static void pop_frame(int32_t y, int32_t h)             /* ce qui est dessous : quatre fois plus sombre */
{
    int32_t i, k;
    uint32_t n = cv_w * cv_h;
    td_mix(0x1234u + (uint32_t)y);
    if (!R.dry)
        for (i = 0; i < (int32_t)n; i++)
            cv_px[i] = swap16((swap16(cv_px[i]) >> 2) & 0x39E7u);
    td_box(12, y, 216, h, C_V1);
    td_box(13, y + 1, 214, h - 2, C_BG);
    for (k = 0; k < 4; k++)
        td_box(k & 1 ? 227 : 12, k & 2 ? y + h - 1 : y, 1, 1, C_BG);
}
static void pop_brace(const char *s, int32_t y, const char *num)     /* { le choix } en grand ; plus petit s'il est trop long */
{
    int32_t w1 = num ? td_w(num, 16) + 8 : 0, z = w1 + td_w(s, 24) > 176 ? 16 : 24, w = w1 + td_w(s, z), x = 120 - w / 2;
    if (num)
        td_text(num, x, y, 16, C_V1, 0);
    td_text(s, x + w1, y, z, C_W, 0);
    td_text("{", x - 8, y, 24, C_V1, 2);
    td_text("}", x + w + 8, y, 24, C_V1, 0);
}
static void pop_draw(void)
{
    char t[40];
    int32_t i, n;
    if (S.pop == POP_NONE)
        return;
    if (S.pop == POP_ALGO) {
        const tox_algo_t *a = &TOX_ALGOS[S.sel];
        pop_frame(34, 172);
        td_text(TOX_ALGOS[(S.sel + TOX_N - 1) % TOX_N].name, 120, 57, 16, C_GLOW, 1);
        tox_two(t, S.sel + 1);
        pop_brace(a->name, 88, t);
        td_text(TOX_ALGOS[(S.sel + 1) % TOX_N].name, 120, 113, 16, C_GLOW, 1);
        td_box(24, 122, 192, 1, C_V2);
        tox_fam(t);
        td_text(t, 120, 136, 8, C_ROSE, 1);
        td_wrap(a->phrase, 120, 155, 200, 16, 17, 3, C_W, 1);
        return;
    }
    if (S.pop == POP_INFO) {                            /* HOME tenu : la version, la batterie, les auteurs et la licence */
        static const char *const batt[5] = {"VIDE", "1/3", "2/3", "PLEINE", "USB"};
        pop_frame(34, 172);
        pop_brace("TOXIC", 66, 0);
        td_text(FELUCCA_VERSION, 120, 84, 8, C_ROSE, 1);
        str_cpy(t, "BATTERIE : ", sizeof t);
        str_cpy(t + 11, batt[clamp(batt_shown(), 0, 4)], 8);
        td_text(t, 120, 98, 8, C_W, 1);
        td_box(24, 106, 192, 1, C_LINE);
        td_text("PAR PSYCHOLLAPSE", 120, 122, 8, C_W, 1);
        td_text("D'APRES FELUCCA 1.8.4", 120, 142, 8, C_W, 1);
        td_text("(C) 2026 LEO KUROSHITA", 120, 154, 8, C_DIM, 1);
        td_text("HUGELTON INSTRUMENTS", 120, 166, 8, C_DIM, 1);
        td_text("LICENCE GPL-3.0, SANS GARANTIE", 120, 186, 8, C_DIM, 1);
        return;
    }
    pop_frame(75, 88);
    if (S.pop == POP_MSG) {
        if (td_w(S.msg, 16) > 170)
            td_wrap(S.msg, 120, 116, 190, 16, 18, 3, C_W, 1);
        else
            pop_brace(S.msg, 127, 0);
    } else if (S.pop == POP_CLEAR) {
        pop_brace("CLEAR ?", 118, 0);
        td_box(40, 136, 160, 6, C_OFF);
        td_box(40, 136, clamp((int32_t)(S.now - S.clr_t), 0, (int32_t)S.clr_ms) * 160 / (int32_t)S.clr_ms, 6, C_V1);
    } else {
        i = tox_cur();
        n = tox_ncur();
        if (n > 1) {
            tox_nname(t, (i + n - 1) % n);
            td_text(t, 120, 97, 16, C_GLOW, 1);
            tox_nname(t, (i + 1) % n);
            td_text(t, 120, 155, 16, C_GLOW, 1);
        }
        tox_two(t, i + 1);
        pop_brace(tox_pname(i), 127, t);
    }
}

/* ================================================================ une image */
static void tox_region(uint32_t k, int32_t x, int32_t y, int32_t w, int32_t h, void (*draw)(uint32_t), uint32_t arg)
{
    R.x = x;
    R.y = y;
    R.w = w;
    R.h = h;
    R.dry = 1;
    R.sum = 2166136261u + S.page * 77u + (uint32_t)(y * 256 + h) * 65537u;   /* (une région qui bouge est toujours redessinée) */
    draw(arg);
    pop_draw();
    if (R.sum == tox_sum[k])
        return;
    tox_sum[k] = R.sum;
    R.dry = 0;
    cv_oy = 0;
    cv_begin((uint32_t)w, (uint32_t)h, C_BG);
    draw(arg);
    pop_draw();
    cv_blit((uint32_t)x, (uint32_t)y);
}
static void rg_home(uint32_t k)
{
    if (k == 0)
        home_head();
    else if (k == 1)
        tox_view(TOX_ALGOS[S.sel].view, 8, home_top(), 224, HOME_VH);
    else if (k == 2)
        home_text();
    else
        home_foot();
}
static void rg_page(uint32_t k)
{
    if (k == 0)
        page_tabs();
    else if (k == 1)
        page_top();
    else if (k == 2)
        page_foot();
    else
        page_pot(k - 3u);
}
static void rg_uboot(uint32_t left)
{
    char t[4];
    td_text("MISE A JOUR", 120, 90, 24, C_W, 1);
    tox_dec(t, (int32_t)left, 0);
    pop_brace(t, 130, 0);
}

static void tox_draw(void)
{
    static uint8_t home = 0xFF, was;
    uint32_t k, i;
    int32_t m = 0;
    ui.frame++;
    if (!scr_frame())                                   /* écran éteint */
        return;
    S.dt = fm1_ms - S.now;
    S.now = fm1_ms;
    if (S.pop && S.now - S.pop_t > S.pop_ms)
        S.pop = POP_NONE;
    k = ui.uboot ? 2u : S.page == PG_HOME;
    if (home != k || ui.force || was != ui.uboot) {     /* un autre écran : tout est à refaire */
        home = (uint8_t)k;
        was = ui.uboot;
        ui.force = 0;
        for (i = 0; i < NELEM(tox_sum); i++)
            tox_sum[i] = 0;
    }
    tox.tap = S.page == PG_HOME && !ui.uboot;
    if (!tox_fx.rng) {
        tox_fx.rng = 0x2F6E2B1;
        for (i = 0; i < 44u; i++) {                     /* PHISEM : les grains au fond, étalés */
            tox_fx.x[i] = (int16_t)(i * 1597u % 4096u);
            tox_fx.y[i] = 4096;
        }
    }
    if (ui.uboot) {
        S.pop = POP_NONE;
        tox_region(0, 0, 0, 240, 60, rg_uboot, ui.uboot);
        tox_region(1, 0, 60, 240, 120, rg_uboot, ui.uboot);
        tox_region(2, 0, 180, 240, 60, rg_uboot, ui.uboot);
    } else if (S.page == PG_HOME) {
        if (S.pop == POP_NONE) {                        /* (sous un pop-up, l'onde est figée) */
            memcpy(tox_snap, tox_scope, sizeof tox_snap);
            for (i = 0; tox.tapv && i < 256u; i++) {
                int32_t a = tox_snap[(tox.sw + TOX_SCOPE - 256u + i) % TOX_SCOPE];
                a = a < 0 ? -a : a;
                m = a > m ? a : m;
            }
        }
        S.level = S.level * 7 / 8 > m >> 6 ? S.level * 7 / 8 : m >> 6;
        tox_st = tox_pa.wave == SFX_ALGO && TT->engine == ENGI_TOXIC ?
                 sfx_alg_state((sfx_part_t *)ENG_MEM(0), tox.tapv ? (uint32_t)(tox.tapv - TT->v) % NVOICE : 0u) : 0;
        if (!tox_st)
            tox_st = ENG_MEM(0);
        tox_region(0, 0, 0, 240, 36, rg_home, 0);
        i = (uint32_t)home_top() + HOME_VH + 4u;        /* la coupure entre le dessin et le texte */
        tox_region(1, 0, HOME_Y0, 240, (int32_t)i - HOME_Y0, rg_home, 1);
        tox_region(2, 0, (int32_t)i, 240, HOME_Y1 - (int32_t)i, rg_home, 2);
        tox_region(3, 0, HOME_Y1, 240, 240 - HOME_Y1, rg_home, 3);
        S.slide = S.slide * 7 / 10;
        if (S.slide > -20 && S.slide < 20)
            S.slide = 0;
    } else {
        tox_region(0, 0, 0, 240, 20, rg_page, 0);
        tox_region(1, 0, 20, 240, 84, rg_page, 1);
        for (k = 0; k < 4u; k++)
            tox_region(3u + k, (int32_t)k * 60, 104, 60, 104, rg_page, 3u + k);
        tox_region(2, 0, 208, 240, 32, rg_page, 2);
    }
    scr_shown();
}
