/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Le dessin de l'interface TOXIC (inclus par tox_ui.c) : les primitives, l'accueil, les pages, les pop-ups. Les 34 animations de l'accueil
 * sont dans tox_anim.c. Positions, tailles
 * et couleurs : celles de la maquette. Coordonnées de l'écran (240 x 240) partout ; la région en cours découpe.
 *
 * Unités : px, ou Q8 (1/256 de px) quand c'est écrit ; angles en tours, 2^32 = un tour (sine_i : Q15) ; réglages 0 .. 127. */

/* Le violet principal C_V1 domine partout : titres, tracés, potards ; C_LINE, C_MID et C_OFF sont le même, mélangé au fond (45, 60 et
 * 30 %). Le violet secondaire C_V2 va à ce qui accompagne : famille, onglets inactifs, noms des réglages SELECT, trame sous les courbes,
 * suite des notes tenues ; et au départ des dégradés (td_grad). Charte, § 1. */
enum { C_BG = 0x0801, C_V1 = 0xC81E, C_ROSE = 0xE21F, C_W = 0xFFFF, C_DIM = 0xC618, C_LINE = 0x600E,
       C_MID = 0x7812, C_OFF = 0x4009, C_CELL = 0x1864, C_V2 = 0x895C };
#define TURN(a, b) ((uint32_t)((0x100000000ull * (a)) / (b)))       /* a / b de tour, constantes seulement */

/* ================================================================ primitives */
static struct { int32_t x, y, w, h, cx0, cx1; uint32_t sum; uint8_t dry; } R;     /* la région ; cx0..cx1 : découpe en plus */
static uint32_t tox_sum[9];                             /* la somme de chaque région à l'écran */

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
/* la trame entre une courbe et sa base, une colonne sur 4 (x : multiple de 4) ; à dessiner avant le trait, qui passe par-dessus */
static void td_under(int32_t x, int32_t y, int32_t base)
{
    int32_t h = y < base ? base - y : y - base;
    if (!(x & 3) && h > 1)
        td_box(x, (y < base ? y : base) + 1, 1, h - 1, C_V2);
}
static uint16_t td_rgb(int32_t r, int32_t g, int32_t b)
{
    r = clamp(r, 0, 255);
    g = clamp(g, 0, 255);
    b = clamp(b, 0, 255);
    return (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
}
static uint16_t td_grad(int32_t m)                      /* m 0 .. 256 : part du violet secondaire, déjà au principal aux 3/8 */
{
    m = m > 96 ? 256 : m * 8 / 3;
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
static int32_t td_exp(int32_t x) { return (int32_t)exp2_neg((uint32_t)clamp(x, 0, 16 << 16)); }     /* 2^-x, x Q16 -> Q15 */

/* ================================================================ ce que les animations lisent */
static int16_t tox_snap[TOX_SCOPE] __attribute__((section(".pool")));      /* l'onde, figée pour l'image en cours */
#define AN_SWAP(c) swap16(c)
#include "tox_anim.c"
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
        q = base - ((q > 40960 ? 40960 : q) * u >> 15);
        td_under(x + i, q, base + 1);
        td_to(x + i, q);
    }
}
/* ================================================================ les textes */
static char *tox_two(char *o, int32_t v)                /* au moins 2 chiffres */
{
    if (v < 10)
        *o++ = '0';
    return tox_dec(o, v, 0);
}
static const char *tox_pname(int32_t i)                 /* le nom du preset i de l'algo choisi */
{
    static tox_pr_t r;
    tox_find(S.ti, i, &r);
    return r.name;
}
static void tox_nname(char *o, int32_t i)               /* « 07 NOM » */
{
    o = tox_two(o, i + 1);
    *o++ = ' ';
    str_cpy(o, tox_pname(i), 16);
}
static void tox_value(uint32_t id, char *o)             /* la valeur d'un réglage, écrite */
{
    int32_t v = tox_get(id);
    static const char *const nn[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (id <= X_C && tox_abc(id) == -2 && tox_pr.nat == 2u) {     /* RATIO de FM : le vrai rapport */
        str_cpy(o, N_SFX_RATIO[tox_pa.ratio & 15], 16);
        return;
    }
    if (id == X_LDEST && v >= LD_A && v <= LD_C) {      /* A B C : le nom du potard de l'algo */
        str_cpy(o, tox_label(X_A + (uint32_t)(v - LD_A)), 16);
        return;
    }
    if (TX[id].names) {
        str_cpy(o, TX[id].names[clamp(v, 0, TX[id].hi)], 16);
        return;
    }
    switch (TX[id].fmt) {
    case F_SGN: tox_dec(o, v, 1); break;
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
    default: tox_dec(o, v, 0); break;
    }
}

/* ================================================================ l'accueil */
/* de haut en bas : l'en-tête, le dessin sur toute la largeur, puis le texte, centré dans la place qui reste, qu'il ait 2, 3 ou 4 lignes */
enum { HOME_Y0 = 40, HOME_YT = HOME_Y0 + AN_H, HOME_Y1 = 214, HOME_LEAD = 17 };
static void home_head(void)                             /* le nom et le tempo en 24 px ; la famille, et l'horloge externe si elle donne le tempo */
{
    const tox_algo_t *a = &TOX_ALGOS[S.ti];
    char t[12];
    td_text(a->name, 8, 21, 24, C_V1, 0);
    td_text("BPM", 232, 21, 8, C_DIM, 2);
    tox_dec(t, song.g[G_BPM], 0);
    td_text(t, 232 - td_w("BPM", 8) - 3, 21, 24, C_W, 2);
    td_text(a->fam, 8, 36, 16, C_V2, 0);
    if (song.g[G_CLOCK])
        td_text(N_CLOCK[song.g[G_CLOCK] == 1 ? 1 : 2], 232, 36, 16, C_ROSE, 2);
}
static void home_text(void)
{
    const char *s = TOX_ALGOS[S.ti].text;
    int32_t n = td_wrap(s, 0, 0, 224, 16, HOME_LEAD, 0, 0, 0);
    n = n > 4 ? 4 : n;                                  /* (10 : une capitale en 16 px) */
    td_wrap(s, 8, HOME_YT + (HOME_Y1 - HOME_YT - 10 - (n - 1) * HOME_LEAD) / 2 + 10, 224, 16, HOME_LEAD, 4, C_W, 0);
}
static void home_foot(void)                             /* le preset choisi, qui glisse à sa place */
{
    int32_t o = S.slide * 14 / 256, w;
    uint32_t num = S.tp < 99 ? 3 : 4;                   /* « 07 » et l'espace : en violet secondaire, à part du nom */
    char t[24];
    td_box(8, 215, 224, 1, C_V1);
    tox_nname(t, S.tp);
    w = td_w(t, 16);
    if (o > -14)
        td_text(tox_pname(S.tp), td_textn(t, num, 120 - (w >> 1), 232 + o, 16, C_V2), 232 + o, 16, C_W, 0);
    if (!o) {
        td_text("{", 112 - w / 2, 232, 16, C_V1, 2);
        td_text("}", 128 + w / 2, 232, 16, C_V1, 0);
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
static void top_name(void)
{
    const tox_algo_t *a = &TOX_ALGOS[S.ti];
    td_text(a->name, 8, 44, 24, C_V1, 0);
    td_text(a->fam, 232, 44, 16, C_V2, 2);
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
        f = 76 - (f * a / 127 * 48 >> 12);
        td_under(8 + i, f, 77);
        td_to(8 + i, f);
    }
    td_box(8, 77, 224, 1, C_OFF);
}
static void top_mix(void)
{
    static const uint8_t id[4] = {X_OSC, X_NOISE, X_RING, X_ROUGH};
    int32_t i, k;
    for (i = 0; i < 4; i++) {
        int32_t y = 26 + i * 15, v = tox_get(id[i]);
        td_text(TX[id[i]].label, 8, y + 9, 16, C_W, 0);
        td_box(64, y, 168, 8, C_OFF);
        for (k = 0; k * 127 < 168 * v; k += 4)
            td_box(64 + k, y, 3, 8, td_grad(k * 256 / 168));
    }
}
static void top_filt(void)
{
    int32_t t = tox_get(X_FTYPE), c = tox_get(X_CUT), r = tox_get(X_RESO);
    if (t == SFX_OFF) {
        td_text("SANS FILTRE", 120, 50, 16, C_DIM, 1);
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
    int32_t px[5] = {8, x, y, z, z + r > 232 ? 232 : z + r}, py[5] = {80, 26, s, s, 80}, i, k;
    for (k = 0; k < 4; k++)                             /* chaque segment fait au moins 6 px : pas de division par 0 */
        for (i = px[k]; i < px[k + 1]; i++)
            td_under(i, py[k] + (py[k + 1] - py[k]) * (i - px[k]) / (px[k + 1] - px[k]), 81);
    td_poly(C_V1);
    for (k = 0; k < 5; k++)
        td_to(px[k], py[k]);
    td_box(x - 2, 24, 5, 5, C_W);
    td_box(y - 2, s - 2, 5, 5, C_W);
    td_box(z - 2, s - 2, 5, 5, C_W);
    td_box(8, 81, 224, 1, C_OFF);
}
static void top_lfo(void)
{
    int32_t w = tox_get(X_LWAVE), dp = tox_get(X_LDEPTH), n = 127 + tox_get(X_LRATE) * 7, i, v;
    td_box(8, 60, 224, 1, C_OFF);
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
        v = 60 - ((v * 32 >> 8) * dp / 127 >> 7);
        td_under(8 + i, v, 60);
        td_to(8 + i, v);
    }
}
static void top_fx(void)
{
    static const uint8_t id[4] = {X_DRIVE, X_CRUSH, X_DELAY, X_REVERB};
    static const uint8_t wd[4] = {50, 54, 54, 64};      /* chaque case à la largeur de son nom, en 16 px comme les potards */
    int32_t i, x = 3;
    for (i = 0; i < 4; i++) {
        int32_t v = tox_get(id[i]), w = wd[i], tx = x + (w - td_w(TX[id[i]].label, 16) + 2) / 2;
        td_box(x, 32, w, 40, v ? C_V1 : C_LINE);
        td_box(x + 1, 33, w - 2, 38, C_BG);
        if (v)
            td_box(x + 1, 71 - v * 37 / 127, w - 2, v * 37 / 127, C_V2);
        td_text(TX[id[i]].label, tx, 57, 16, v ? C_W : C_DIM, 0);
        if (i < 3)
            td_box(x + w, 51, 4, 2, C_MID);
        x += w + 4;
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
            td_box(9 + i * 14, 63, 11, 11, on ? C_V2 : C_OFF);
    if (!on)
        td_text("OFF", 232, 92, 16, C_DIM, 2);
}
static void top_prst(void)
{
    int32_t i, s = tox_get(X_SPREAD), poly = tox_get(X_VMODE);
    td_text(tox_pname(S.tp), 8, 44, 24, C_W, 0);
    td_text("L", 6, 83, 16, C_V2, 0);
    td_text("R", 234, 83, 16, C_V2, 2);
    td_box(20, 78, 200, 1, C_V2);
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
            td_box(m, 76 - i * 46 / o, 2, 1, C_V2);
}
/* le pas qui joue, -1 à l'arrêt */
static int32_t tox_playhead(void) { return song.playing && TT->seq_pos < 0x7FFFFFFFu ? TT->seq_idx % (int32_t)tox_len() : -1; }
static int32_t step_bank(void) { int32_t p = tox_playhead(); return (p >= 0 ? p : S.cur) & ~15; }
/* le pas où commence la note qu'on entend au pas i, -1 si aucune : on remonte les TIE, du pas 1 au dernier pas de la boucle s'il le faut */
static int32_t step_head(int32_t i)
{
    int32_t n;
    for (n = 0; n < (int32_t)NSTEP && i >= 0; n++) {
        if (tox_note_at((uint32_t)i))
            return i;
        if (TT->step[i].time != ST_TIE)
            break;
        i = (i ? i : (int32_t)tox_len()) - 1;
    }
    return -1;
}
static int step_tied(int32_t i) { i = i == (int32_t)tox_len() ? 0 : i; return i < (int32_t)NSTEP && TT->step[i].time == ST_TIE; }
static void top_step(void)
{
    int32_t i, now = tox_playhead(), b = step_bank(), len = (int32_t)tox_len(), lo = 60, hi, k;
    for (i = 0; i < (int32_t)NSTEP; i++)
        if (tox_note_at((uint32_t)i) && tox_note_end((uint32_t)i, 0) < lo)
            lo = tox_note_end((uint32_t)i, 0);
    for (i = 0, hi = lo + 12; i < (int32_t)NSTEP; i++)
        if (tox_note_at((uint32_t)i) && tox_note_end((uint32_t)i, 1) > hi)
            hi = tox_note_end((uint32_t)i, 1);
    for (i = 0; i < 16; i++) {
        if (b + i == now)
            td_box(8 + i * 14, 28, 13, 62, C_OFF);
        if (!(i & 3))
            td_box(8 + i * 14, 28, 1, 62, C_LINE);
        if (b + i >= len)
            td_box(11 + i * 14, 58, 7, 1, C_OFF);
    }
    for (i = 0; i < 16; i++) {
        const step_t *s;
        int32_t x = 8 + i * 14, x0, x1, l, h, y, on, j, more, at = b + i;
        if (!tox_note_at((uint32_t)at) && (i || (at = step_head(b)) < 0))
            continue;                                   /* au 1er pas de la page : la note commencée avant elle, si elle dure encore */
        s = &TT->step[at];
        for (l = 1; i + l < 16 && TT->step[b + i + l].time == ST_TIE; l++)
            ;
        more = step_tied(b + i + l);                    /* elle continue sur une autre page : la barre va jusqu'au bord de l'écran */
        x0 = at == b + i ? x + 1 : 0;
        x1 = more && i + l == 16 ? 240 : x + l * 14 - 2;
        h = s->flags & SF_ACCENT ? 7 : 4;
        on = now >= 0 && step_head(now) == at;
        for (j = 0; j < s->n && j < 4; j++) {           /* un accord : une barre par note */
            y = 86 - (s->note[j] - lo) * 54 / (hi - lo);
            td_box(x0, y - h / 2, x1 - x0, h, on ? C_W : C_V2);
            if (!on && at == b + i)                     /* le départ de la note en principal, sa tenue en secondaire */
                td_box(x + 1, y - h / 2, 11, h, C_V1);
            for (k = 0; (s->flags & SF_SLIDE) && !more && k < 4; k++)
                td_box(x + l * 14 + k * 3 - 2, y, 1, 2, C_DIM);
        }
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
/* les 16 cases. Pleine : en cours ; bord violet : enregistrée ; sombre : libre ; cadre blanc : choisie ; bord rose : la suivante */
static void top_patt(void)
{
    uint32_t i, sel = S.psel, cur = sel == S.pcur, nx = tox_nx.next;
    const tox_pat_t *q = &tox_pats[sel];
    const char *an, *pn, *right;
    char t[48], num[8];
    static tox_pr_t r;
    for (i = 0; i < TOX_NPAT; i++) {
        int32_t x = 9 + ((int32_t)i & 7) * 28, y = 24 + ((int32_t)i >> 3) * 25;
        uint32_t on = i == S.pcur, used = tox_pats[i].used;
        if (i == sel) {
            td_box(x - 2, y - 2, 29, 26, C_W);
            td_box(x - 1, y - 1, 27, 24, C_BG);
        }
        td_box(x, y, 25, 22, on ? C_V1 : nx == i + 1u ? C_ROSE : used ? C_V2 : C_OFF);
        if (!on)
            td_box(x + 1, y + 1, 23, 20, C_BG);
        if (tox_pat_wait(i))                            /* pas encore en flash */
            td_box(x + 19, y + 3, 3, 3, on ? C_W : C_ROSE);
        tox_dec(num, (int32_t)i + 1, 0);
        td_text(num, x + 13, y + 16, 16, on || used ? C_W : C_MID, 1);
    }
    if (!cur && !q->used) {
        td_text("LIBRE", 8, 92, 16, C_DIM, 0);
        return;
    }
    tox_find(cur ? S.ti : q->ti, cur ? S.tp : q->tp, &r);
    an = TOX_ALGOS[cur ? S.ti : q->ti].name;
    pn = r.name;
    tox_dec(num, q->loop[0], 0);
    right = nx == sel + 1u ? "SUIVANT" : cur && tox_pat_dirty() ? "PAS SAUVE" : !q->used ? "LIBRE" : tox_pat_wait(sel) ? N_TWAIT[tox_pat_wait(sel)] : num;
    str_cpy(t, an, 16);
    str_cpy(t + str_len(t), " / ", 4);
    str_cpy(t + str_len(t), pn, 16);
    td_text(right, 232, 92, 16, C_ROSE, 2);
    td_text(td_w(t, 16) + td_w(right, 16) + 8 > 224 ? pn : t, 8, 92, 16, C_W, 0);
}
static void page_top(void)
{
    uint32_t i, id, n = tox_items(S.page);
    char t[20];
    switch (S.page) {
    case PG_ALGO: top_name(); break;
    case PG_MOD: top_mod(); break;
    case PG_MIX: top_mix(); break;
    case PG_FILT: top_filt(); break;
    case PG_ENV: top_env(); break;
    case PG_LFO: top_lfo(); break;
    case PG_FX: top_fx(); break;
    case PG_SLICE: top_slice(); break;
    case PG_PRST: top_prst(); break;
    case PG_ARP: top_arp(); break;
    case PG_STEP: top_step(); break;
    case PG_PATT: top_patt(); break;
    default: top_seq(); break;
    }
    for (i = 4; i < n; i++) {                           /* les réglages de SELECT + ALGORITHM */
        int32_t x = 8 + ((int32_t)i - 4) * 76, w;
        id = tox_item(S.page, i);
        w = td_w(TX[id].label, 8);
        td_text(TX[id].label, x, 98, 8, S.foc == i ? C_ROSE : C_V2, 0);
        if (S.foc == i)
            td_box(x, 101, w, 1, C_ROSE);
        tox_value(id, t);
        td_text(t, x + w + 5, 99, 16, C_W, 0);
    }
}
/* les 4 noms des potards, en 16 px sur une ligne : chacun au-dessus du sien, un peu décalé si le voisin est long */
static void page_labels(void)
{
    int32_t w[4], x[4], k, m;
    for (k = 0; k < 4; k++) {
        w[k] = td_w(tox_label(tox_item(S.page, (uint32_t)k)), 16);
        x[k] = 31 + k * 119 / 2 - w[k] / 2;
        m = k ? x[k - 1] + w[k - 1] + 5 : 3;
        x[k] = x[k] < m ? m : x[k];
    }
    for (k = 3, m = 239; k >= 0; m = x[k] - 5, k--)
        x[k] = x[k] + w[k] > m ? m - w[k] : x[k];
    for (k = 0; k < 4; k++) {
        uint32_t on = S.foc == (uint32_t)k;
        td_text(tox_label(tox_item(S.page, (uint32_t)k)), x[k], 119, 16, on ? C_ROSE : C_W, 0);
        if (on)
            td_box(x[k], 122, w[k] - 2, 1, C_ROSE);
    }
}
static void page_tabs(void)
{
    uint32_t g = TPG[S.page].grp, i;
    int32_t x = 8, w, len, b;
    for (i = 0; i < TGRP_N[g]; i++) {
        uint32_t p = TGRP[g][i], on = p == S.page || (p == PG_FX && S.page == PG_SLICE);
        const char *l = TPG[on ? S.page : p].tab;
        w = td_w(l, on || g ? 16 : 8);
        td_text(l, x, 13, on || g ? 16 : 8, on ? C_W : C_V2, 0);
        if (on)
            td_box(x, 16, w - 2, 1, C_ROSE);
        x += w + (g ? 12 : 8);
    }
    if (S.page == PG_STEP)                              /* les 4 pages de 16 pas */
        for (i = 0, len = (int32_t)tox_len(), b = step_bank(); i < 4u; i++)
            td_box(142 + (int32_t)i * 11, 6, 8, 4, (int32_t)i * 16 >= len ? C_OFF : (int32_t)i * 16 == b ? C_V1 : C_V2);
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
    int32_t xq = 31 * 256 + (int32_t)k * 15232, yq = 152 * 256, x = xq >> 8, lo = TX[id].lo, hi = TX[id].hi, i;
    int32_t fr = (clamp(tox_get(id), lo, hi) - lo) * 256 / (hi - lo), two = lo < -1;
    char t[20];
    uint32_t a;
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
        td_dot(xq + (sine_i(a) * 12 >> 7), yq - (sine_i(a + 0x40000000u) * 12 >> 7), 1, on ? C_ROSE : C_MID);
    }
    a = PA0 + (uint32_t)fr * PSP;
    td_line((xq + (sine_i(a) * 3 >> 7)) >> 8, (yq - (sine_i(a + 0x40000000u) * 3 >> 7)) >> 8, (xq + (sine_i(a) * 11 >> 7)) >> 8,
            (yq - (sine_i(a + 0x40000000u) * 11 >> 7)) >> 8, C_W);
#undef PA0
#undef PSP
    tox_value(id, t);
    if (id == X_PSON)                                   /* CHANGE à côté de CHANGE : un peu d'air entre les deux */
        x -= 5;
    if (td_w(t, 16) > (id == X_LDEST || id == X_PSON || id == X_PTEMPO ? 60 : 58))   /* (DEST : 2 px de plus, le vide après la dernière lettre ; BOUCLE reste grand) */
        td_text(t, x, 194, 8, C_W, 1);
    else
        td_text(t, x, 197, 16, C_W, 1);
}
static void page_foot(void)
{
    char t[12];
    td_box(0, 208, 240, 1, C_V1);
    tox_two(t, S.tp + 1);
    td_text(t, 8, 229, 16, C_V1, 0);
    td_text(tox_pname(S.tp), 14 + td_w(t, 16), 229, 16, C_W, 0);
    td_text(TOX_ALGOS[S.ti].name, 232, 229, 16, C_ROSE, 2);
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
        const tox_algo_t *a = &TOX_ALGOS[S.ti];
        pop_frame(34, 172);
        td_text(TOX_ALGOS[tox_next(-1)].name, 120, 57, 16, C_W, 1);
        tox_two(t, tox_rank(S.ti) + 1);
        pop_brace(a->name, 88, t);
        td_text(TOX_ALGOS[tox_next(1)].name, 120, 113, 16, C_W, 1);
        td_box(24, 122, 192, 1, C_V1);
        td_text(a->fam, 120, 140, 16, C_ROSE, 1);
        td_wrap(a->phrase, 120, 160, 200, 16, 17, 3, C_W, 1);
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
    } else if (S.pop == POP_SAVE) {
        uint32_t to = tox_pat_target();
        str_cpy(t, "SAVE > ", sizeof t);
        tox_two(t + 7, (int32_t)to + 1);
        pop_brace(t, 118, 0);
        td_box(40, 136, 160, 6, C_OFF);
        td_box(40, 136, clamp((int32_t)(S.now - S.save_t), 0, 1000) * 160 / 1000, 6, C_V1);
        if (to != S.pcur && tox_pats[to].used) {        /* un autre pattern est là */
            str_cpy(t, "REMPLACE ", sizeof t);
            str_cpy(t + 9, TOX_ALGOS[tox_pats[to].ti].name, 16);
            td_text(t, 120, 156, 8, C_W, 1);
        }
    } else if (S.pop == POP_UNSAVED) {
        pop_brace("PAS SAUVE", 118, 0);
        td_text(S.pkey ? "MEME TOUCHE : LANCER QUAND MEME" : "PLAY : LANCER QUAND MEME", 120, 142, 8, C_W, 1);
    } else if (S.pop == POP_CLEAR) {
        str_cpy(t, S.clr_pat ? "EFFACER " : "CLEAR ?", sizeof t);
        if (S.clr_pat) {                                /* sur PATT : le pattern choisi, et son algo */
            tox_two(t + 8, S.clr_pat);
            td_text(TOX_ALGOS[tox_pats[S.clr_pat - 1u].ti].name, 120, 156, 8, C_W, 1);
        }
        pop_brace(t, 118, 0);
        td_box(40, 136, 160, 6, C_OFF);
        td_box(40, 136, clamp((int32_t)(S.now - S.clr_t), 0, (int32_t)S.clr_ms) * 160 / (int32_t)S.clr_ms, 6, C_V1);
    } else {
        i = S.tp;
        n = tox_count(S.ti);
        if (n > 1) {
            tox_nname(t, (i + n - 1) % n);
            td_text(t, 120, 97, 16, C_W, 1);
            tox_nname(t, (i + 1) % n);
            td_text(t, 120, 155, 16, C_W, 1);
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
        {
        if (R.dry)
            td_mix(AN.t ^ (uint32_t)AN.view << 24);     /* une image nouvelle : tout le dessin change */
        else
            an_draw(cv_px);
    }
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
    else if (k == 3)
        page_labels();
    else if (k < 8u)
        page_pot(k - 4u);
    else
        for (k = 0; k < 4u; k++)                        /* PATT : les 4 valeurs ensemble, l'une déborde de sa colonne */
            page_pot(k);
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
    static uint32_t anim;                               /* la dernière image du dessin */
    uint32_t k, i;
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
    if (ui.uboot) {
        S.pop = POP_NONE;
        tox_region(0, 0, 0, 240, 60, rg_uboot, ui.uboot);
        tox_region(1, 0, 60, 240, 120, rg_uboot, ui.uboot);
        tox_region(2, 0, 180, 240, 60, rg_uboot, ui.uboot);
    } else if (S.page == PG_HOME) {
        /* le dessin : 30 images par seconde au plus ; sous un pop-up il s'arrête (sauf pour changer d'algo) */
        if (AN.view != TOX_ALGOS[S.ti].view + 1u || (S.pop == POP_NONE && S.now - anim >= 30u)) {
            memcpy(tox_snap, tox_scope, sizeof tox_snap);
            AN.wave = tox_snap;
            AN.wpos = tox.sw;
            AN.inc = tox.inc;
            AN.out = TT->peak;                          /* mesurée par fx.c mix_part ; remise à zéro : la crête d'une image à l'autre */
            TT->peak = 0;
            AN.st = tox_pa.wave == SFX_ALGO && TT->engine == ENGI_TOXIC && tox_pa.alg == TOX_ALGOS[S.ti].alg ?
                    sfx_alg_state((sfx_part_t *)ENG_MEM(0), tox.tapv ? (uint32_t)(tox.tapv - TT->v) % NVOICE : 0u) : 0;
            AN.a = clamp(tox_get(X_A), 0, 127);
            AN.b = clamp(tox_get(X_B), 0, 127);
            AN.c = clamp(tox_get(X_C), 0, 127);
            an_tick(TOX_ALGOS[S.ti].view, S.now - anim, tox.tapv);
            anim = S.now;
        }
        tox_region(0, 0, 0, 240, HOME_Y0, rg_home, 0);
        tox_region(1, 0, HOME_Y0, AN_W, AN_H, rg_home, 1);
        tox_region(2, 0, HOME_YT, 240, HOME_Y1 - HOME_YT, rg_home, 2);
        tox_region(3, 0, HOME_Y1, 240, 240 - HOME_Y1, rg_home, 3);
        S.slide = S.slide * 7 / 10;
        if (S.slide > -20 && S.slide < 20)
            S.slide = 0;
    } else {
        tox_region(0, 0, 0, 240, 20, rg_page, 0);
        tox_region(1, 0, 20, 240, 84, rg_page, 1);
        i = S.page == PG_PATT;
        for (k = 0; k < 4u; k++)
            tox_region(4u + k, (int32_t)k * 60, 125, 60, i ? 55 : 83, rg_page, 4u + k);
        if (i)
            tox_region(8, 0, 180, 240, 28, rg_page, 8);
        else
            tox_sum[8] = 0;
        tox_region(3, 0, 104, 240, 21, rg_page, 3);
        tox_region(2, 0, 208, 240, 32, rg_page, 2);
    }
    scr_shown();
}
