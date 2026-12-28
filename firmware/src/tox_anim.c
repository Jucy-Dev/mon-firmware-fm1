/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Les animations de l'accueil : une scène par algo, sur 240 x 100 px. Le MÊME fichier sert au firmware (inclus par tox_draw.c) et à la maquette
 * (inclus par proto/maquette/web.c) : une animation ne s'écrit qu'une fois.
 *
 * Une scène montre l'image que le son évoque (un ressort, un feu, un oiseau), pas un graphique. Elle suit ce qu'on entend :
 *   AN.e    le volume de la note, 0 .. 256 (l'enveloppe, 256 = la plus forte des dernières secondes)
 *      AN.hit  256 à chaque nouvelle note, puis retombe en ~0,3 s
 *   AN.out  ce qu'on entend vraiment : la crête de la piste depuis l'image d'avant, après filtre et volume (AN.e, lui, reste au plus haut tant
 *           que la note est tenue, même si le filtre la ferme)
 *   AN.note la note jouée                                     AN.a/b/c  les 3 potards de l'algo, 0 .. 127
 *   AN.st   l'état du vrai calcul (0 si l'algo ne joue pas encore)
 *
 * Une image se fait en deux couches de LUMIÈRE (0 .. 255), changées en couleurs à la fin par une seule rampe : fond, violets, rose, blanc.
 *   an_g   le halo, à demi-résolution. Il reste d'une image à l'autre et s'éteint peu à peu : les traînées et la lueur viennent de là.
 *   an_px  l'image nette, traits lissés ; c'est le canevas de l'écran, qui sert de brouillon : pas de mémoire en plus.
 *
 * Unités : px ou Q8 (1/256 px) quand c'est écrit ; angles sur 16 bits (65536 = un tour) ; tout en entiers 32 bits, sans multiplication 64 bits.
 * Boucle principale seulement, jamais l'interruption audio. Dessins originaux ; les formules reprises d'un algo sont dans son fichier.
 *
 * L'hôte définit : AN_SWAP(c), l'ordre des octets de l'écran. */

enum { AN_W = 240, AN_H = 100, GL_W = AN_W / 2, GL_H = AN_H / 2, AN_CX = 120, AN_CY = AN_H / 2, AN_SCOPE_N = 2048 };
typedef struct { int16_t x, y, vx, vy; } an_dot_t;
static struct {
    uint32_t t, dt, age;                                /* ms depuis le début de la scène, ms depuis l'image d'avant, l'âge de la voix */
    int32_t e, pk, out, hit, note, a, b, c, fe;                  /* fe : l'enveloppe du filtre des 4 ondes d'origine, 0 .. 4096 */
    int32_t l;                                          /* la lumière d'ensemble, 110 .. 256 : une scène ne s'éteint jamais tout à fait */
    int32_t rng;
    uint8_t view, hue, born;                            /* born : la première image de la scène */
    const void *st;
    const int16_t *wave;                                /* l'onde figée, AN_SCOPE_N points ; wpos : le plus ancien */
    uint32_t wpos, inc;
    /* la mémoire de la scène, à zéro quand on change d'algo */
    union {
        struct { uint32_t p[16]; int32_t v[16]; } o;
        struct { an_dot_t d[48]; uint8_t f[48]; } d;
        struct { an_dot_t d[48]; uint8_t f[48]; int32_t open, w, h, max; } m;
        struct { int32_t off, wait, n; uint8_t reg[32]; } reg;
        struct { uint8_t y[120], w[120]; uint32_t p; int32_t at; } trail;
        struct { int32_t x[3], y[3], z[3]; int16_t px[3][40], py[3][40]; uint32_t n; } lz;
    } m;
} AN __attribute__((section(".pool")));
static uint8_t an_g[GL_W * GL_H] __attribute__((section(".pool")));
static uint16_t an_pal[256] __attribute__((section(".pool")));
static uint16_t *an_px;                                 /* AN_W x AN_H */

/* ================================================================ la boîte à outils */
static int32_t an_s(uint32_t a) { return sine_i(a << 16); }                 /* sinus et cosinus, Q15 */
static int32_t an_c(uint32_t a) { return sine_i((a << 16) + 0x40000000u); }
static int32_t an_abs(int32_t x) { return x < 0 ? -x : x; }
static int32_t an_sqrt(uint32_t v)                      /* racine entière */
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
static uint32_t an_rnd(void) { return noise32(&AN.rng) >> 16; }             /* 0 .. 65535 */
static int32_t an_l(int32_t v) { return v * AN.l >> 8; }
static int32_t an_ease(int32_t x, int32_t to, int32_t ms)                   /* va vers `to`, en ~ms, quelle que soit la cadence */
{
    int32_t d = to - x, s = d * clamp((int32_t)AN.dt * 256 / ms, 1, 256) / 256;
    return s ? x + s : to;
}
/* éclairer un point : v 0 .. 256, « écran » (deux lumières ne dépassent jamais le blanc) */
static inline void an_put(int32_t x, int32_t y, int32_t v)
{
    if ((uint32_t)x < AN_W && (uint32_t)y < AN_H) {
        uint16_t *p = &an_px[y * AN_W + x];
        *p = (uint16_t)(*p + (((256 - *p) * v) >> 8));
    }
}
static inline void an_gput(int32_t x, int32_t y, int32_t v)
{
    if ((uint32_t)x < GL_W && (uint32_t)y < GL_H) {
        uint8_t *p = &an_g[y * GL_W + x];
        *p = (uint8_t)clamp(*p + (((256 - *p) * v) >> 8), 0, 255);
    }
}
/* un trait lissé, coordonnées Q8 ; w = 1 fin, 2 épais, 0 = dans le halo (coordonnées de l'écran aussi). Le dernier point n'est pas dessiné :
 * une courbe faite de traits n'a pas de perles. Principe : X. Wu, « An Efficient Antialiasing Technique », 1991. */
static void an_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t v, int32_t w)
{
    int32_t t, i, i1, y, g, steep, max, one;
    if (!w) {
        x0 /= 2;
        y0 /= 2;
        x1 /= 2;
        y1 /= 2;
    }
    steep = an_abs(y1 - y0) > an_abs(x1 - x0);
    if (steep) {
        t = x0; x0 = y0; y0 = t;
        t = x1; x1 = y1; y1 = t;
    }
    if (x0 > x1) {
        t = x0; x0 = x1; x1 = t;
        t = y0; y0 = y1; y1 = t;
    }
    max = steep ? (w ? AN_H : GL_H) : (w ? AN_W : GL_W);
    i = x0 >> 8;
    i1 = x1 >> 8;
    one = i == i1;
    g = one ? 0 : ((y1 - y0) * 1024 / (x1 - x0)) * 64;  /* pente, Q16 */
    y = y0 * 256 + (g >> 8) * (128 - (x0 & 255));       /* Q16, au milieu de la première colonne */
    if (i < 0) {
        y -= i * g;
        i = 0;
    }
    i1 = i1 > max ? max : i1;
    if (one)
        i1 = i + 1;
    for (; i < i1; i++, y += g) {
        int32_t q = (y >> 8) - 128, j = q >> 8, f = q & 255, a = v * (256 - f) >> 8, b = v * f >> 8;
        if (!w) {
            if (steep) { an_gput(j, i, a); an_gput(j + 1, i, b); } else { an_gput(i, j, a); an_gput(i, j + 1, b); }
        } else if (w == 1) {
            if (steep) { an_put(j, i, a); an_put(j + 1, i, b); } else { an_put(i, j, a); an_put(i, j + 1, b); }
        } else if (steep) {
            an_put(j - 1, i, a); an_put(j, i, v); an_put(j + 1, i, v); an_put(j + 2, i, b);
        } else {
            an_put(i, j - 1, a); an_put(i, j, v); an_put(i, j + 1, v); an_put(i, j + 2, b);
        }
    }
}
static void an_neon(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t v, int32_t w)      /* un trait et sa lueur */
{
    an_line(x0, y0, x1, y1, v, w);
    an_line(x0, y0, x1, y1, v / 3, 0);
}
/* un disque doux, Q8 ; soft = 0 : plein, bord lissé ; 1 : dégradé jusqu'au centre ; dans le halo si glow */
static void an_disc(int32_t x, int32_t y, int32_t r, int32_t v, int32_t soft, int32_t glow)
{
    int32_t i, j, x0, x1, y0, y1, r2;
    if (glow) {
        x /= 2;
        y /= 2;
        r /= 2;
    }
    r = r < 128 ? 128 : r > 60 * 256 ? 60 * 256 : r;
    x0 = clamp((x - r) >> 8, 0, AN_W - 1);
    x1 = clamp((x + r) >> 8, -1, (glow ? GL_W : AN_W) - 1);
    y0 = clamp((y - r) >> 8, 0, AN_H - 1);
    y1 = clamp((y + r) >> 8, -1, (glow ? GL_H : AN_H) - 1);
    r >>= 4;
    r2 = r * r;
    for (j = y0; j <= y1; j++)
        for (i = x0; i <= x1; i++) {
            int32_t dx = (i * 256 + 128 - x) >> 4, dy = (j * 256 + 128 - y) >> 4, d = dx * dx + dy * dy, f;
            if (d >= r2)
                continue;
            f = 256 - d * 32 / (r2 / 8 + 1);
            f = soft ? f * f >> 8 : f * 3 > 256 ? 256 : f * 3;
            if (glow)
                an_gput(i, j, v * f >> 8);
            else
                an_put(i, j, v * f >> 8);
        }
}
static void an_star(int32_t x, int32_t y, int32_t r, int32_t v)             /* un éclat à 4 branches, px */
{
    int32_t i;
    an_put(x, y, v);
    for (i = 1; i <= r; i++) {
        int32_t q = v * (r + 1 - i) / (r + 1);
        an_put(x + i, y, q);
        an_put(x - i, y, q);
        an_put(x, y + i, q);
        an_put(x, y - i, q);
    }
}
static void an_fade(int32_t k)                          /* le halo s'éteint : x k / 256 toutes les 33 ms */
{
    int32_t i;
    k = 256 - (256 - k) * clamp((int32_t)AN.dt, 16, 66) / 33;
    k = k < 0 ? 0 : k;
    for (i = 0; i < GL_W * GL_H; i++)
        an_g[i] = (uint8_t)((an_g[i] * k) >> 8);
}
static void an_blur(void)                               /* le halo s'étale ; `up` garde la ligne d'avant, encore intacte */
{
    uint8_t up[GL_W];
    int32_t x, y;
    memset(up, 0, sizeof up);
    for (y = 0; y < GL_H; y++) {
        uint8_t *p = an_g + y * GL_W;
        int32_t l = 0;
        for (x = 0; x < GL_W; x++) {
            int32_t c = p[x], r = x < GL_W - 1 ? p[x + 1] : 0, d = y < GL_H - 1 ? p[x + GL_W] : 0;
            p[x] = (uint8_t)((c * 4 + l + r + up[x] + d) >> 3);
            up[x] = (uint8_t)c;
            l = c;
        }
    }
}
static void an_up(void)                                 /* le halo, agrandi deux fois et adouci, devient le fond de l'image */
{
    int32_t x, y;
    for (y = 0; y < GL_H; y++) {
        const uint8_t *p = an_g + y * GL_W, *q = y < GL_H - 1 ? p + GL_W : p;
        uint16_t *o = an_px + y * 2 * AN_W;
        for (x = 0; x < GL_W; x++, o += 2) {
            int32_t n = x < GL_W - 1 ? x + 1 : x, a = p[x], b = p[n], c = q[x], d = q[n];
            o[0] = (uint16_t)a;
            o[1] = (uint16_t)((a + b) >> 1);
            o[AN_W] = (uint16_t)((a + c) >> 1);
            o[AN_W + 1] = (uint16_t)((a + b + c + d) >> 2);
        }
    }
}
/* une crête : y Q8 tous les 3 px (81 points) ; elle cache ce qui est derrière, sur `deep` px */
static void an_ridge(const int32_t *y, int32_t deep, int32_t v, int32_t fill, int32_t w)
{
    int32_t i, k, j;
    for (i = 0; i < 80; i++)
        for (k = 0; k < 3; k++) {
            int32_t a = (y[i] + (y[i + 1] - y[i]) * k / 3) >> 8, b = clamp(a + deep, 0, AN_H);
            for (j = a < 0 ? 0 : a; j < b; j++)
                an_px[j * AN_W + i * 3 + k] = (uint16_t)(fill * (b - j) / deep);
        }
    for (i = 0; i < 80; i++)
        an_line(i * 768, y[i], (i + 1) * 768, y[i + 1], v, w);
}
/* une période de l'onde, calée sur un passage par zéro : le point i sur n, Q15 */
#define AN_SAT(i) AN.wave[(AN.wpos + (uint32_t)(i)) % AN_SCOPE_N]
static int32_t an_zero, an_per;
static void an_period(void)
{
    int32_t per = AN.inc >> 8 ? (int32_t)(16777216u / (AN.inc >> 8)) : 200, z = 0;
    an_per = clamp(per, 16, 900);
    while (z < an_per + 2 && !(AN_SAT(z) < 0 && AN_SAT(z + 1) >= 0))
        z++;
    an_zero = z;
}
static int32_t an_wave(int32_t i, int32_t n) { return AN_SAT(an_zero + i * an_per / n); }

/* ================================================================ les scènes */
/* ACID : un ruban liquide. Il se resserre quand le filtre s'ouvre, et ondule plus loin quand RESO monte */
static void an_acid(void)
{
    int32_t i, k, f, wd = 34 + AN.b * 60 / 127, amp;
    AN.m.o.v[0] = an_ease(AN.m.o.v[0], AN.a + (AN.fe * 50 >> 12), 70);
    AN.m.o.p[0] += AN.dt * (uint32_t)(20 + AN.e / 5);
    f = 130 + AN.m.o.v[0] * 7;                          /* tours par demi-écran, Q8 */
    amp = 22 + (AN.e * 25 >> 8);
    an_fade(200);
    an_blur();
    an_up();
    for (k = 6; k >= 0; k--) {
        int32_t x0 = 0, y0 = 0, v = k ? an_l(190 - k * 22) : 256, am = amp * (10 - k) / 10;
        for (i = 0; i <= 80; i++) {
            int32_t u = i * 3 - 120, w = wd * wd * 256 / (wd * wd + u * u), y;
            y = AN_CY * 256 + ((an_s((uint32_t)(u * f * 2) - AN.m.o.p[0] + (uint32_t)k * 4200u) >> 3) * (am * w >> 3) >> 9);
            if (i && k)
                an_line(x0, y0, i * 768, y, v, 1);
            else if (i)
                an_neon(x0, y0, i * 768, y, v, 2);
            x0 = i * 768;
            y0 = y;
        }
    }
}
/* FM : une fleur. RATIO donne le nombre de pétales, INDEX leur longueur ; ils s'ouvrent à chaque note */
static void an_fm(void)
{
    static const uint8_t R[3] = {35, 24, 13};
    int32_t n = clamp((SFX_RATIO_Q12[(AN.a >> 3) & 15] * 3 + 2048) >> 12, 3, 14), i, k, x0 = 0, y0 = 0;
    int32_t in = (3 + AN.b * 11 / 127) * (70 + (AN.e * 3 >> 2)) >> 8;
    AN.m.o.v[0] = an_ease(AN.m.o.v[0], in * 256, 60);
    AN.m.o.p[0] += AN.dt * 7u;
    an_fade(214);
    an_blur();
    an_up();
    for (k = 0; k < 3; k++)
        for (i = 0; i <= 126; i++) {
            uint32_t th = (uint32_t)i * 65536u / 126u;
            int32_t r = R[k] * 256 + ((an_s(th * (uint32_t)n + AN.m.o.p[0] * (k & 1 ? (uint32_t)-3 : 3u)) >> 5) * (AN.m.o.v[0] >> 4) >> 6) * (3 - k) / 3;
            int32_t x = AN_CX * 256 + ((an_c(th + AN.m.o.p[0]) >> 5) * (r >> 3) >> 7) * 9 / 4;
            int32_t y = AN_CY * 256 + ((an_s(th + AN.m.o.p[0]) >> 5) * (r >> 3) >> 7);
            if (i)
                an_neon(x0, y0, x, y, an_l(k == 0 ? 245 : k == 1 ? 180 : 130), k ? 1 : 2);
            x0 = x;
            y0 = y;
        }
    an_disc(AN_CX * 256, AN_CY * 256, 3 * 256 + AN.hit * 6, an_l(256), 0, 0);
    an_disc(AN_CX * 256, AN_CY * 256, 30 * 256, AN.hit / 2, 1, 1);
}
/* BITMASK : les 16 tranches de l'onde, 16 colonnes de lumière au-dessus de l'eau */
static void an_mask(void)
{
    int32_t i, x, y;
    an_period();
    an_fade(200);
    an_up();
    for (i = 0; i < 16; i++) {
        int32_t s = 0, h, k;
        for (k = 0; k < 4; k++)
            s += an_wave(i * 4 + k, 64) >> 2;
        AN.m.o.v[i] = an_ease(AN.m.o.v[i], (6 << 8) + ((s + 32768) >> 8) * (12 + (AN.e * 42 >> 8)), 60);
        h = clamp(AN.m.o.v[i] >> 8, 3, 64);
        for (y = 0; y < h; y++) {
            int32_t v = y >= h - 2 ? an_l(256) : an_l(34 + y * y * 150 / (h * h)), r = y * 2 / 3;
            for (x = i * 15 + 1; x < i * 15 + 14; x++) {
                an_put(x, 68 - y, v);
                if (y % 3 && 70 + r < AN_H)             /* le reflet, plus court et plus sombre */
                    an_put(x, 70 + r, v * (30 - r) / 80);
            }
        }
        an_disc(i * 3840 + 1920, (68 - h) * 256, 12 * 256, AN.hit / 5 + 12, 1, 1);
    }
}
/* NOISE : le vent. CUTOFF lui donne sa vitesse, la note sa force */
static void an_noise(void)
{
    int32_t i, sp = 50 + AN.a * 60 / 127 + (AN.e * 50 >> 8);     /* Q4 px par 33 ms */
    an_fade(222);
    an_blur();
    an_up();
    for (i = 0; i < 48; i++) {
        an_dot_t *d = &AN.m.d.d[i];
        int32_t z = 1 + i % 3, vx, vy, v;
        if (AN.born || d->x > 260 * 16 || d->y < -160 || d->y > AN_H * 16 + 160) {
            d->x = (int16_t)(AN.born || (i & 1) ? (int32_t)(an_rnd() % 240u) * 16 : -(int32_t)(an_rnd() % 600u));
            d->y = (int16_t)((an_rnd() % AN_H) * 16u);
        }
        vx = sp * z / 3 + 8;
        vy = (an_s((uint32_t)d->x * 9u + AN.t * 11u) >> 9) + (an_s((uint32_t)d->y * 30u + (uint32_t)d->x * 5u - AN.t * 17u) >> 10);
        vy = vy * vx / 220;
        d->x = (int16_t)(d->x + vx * (int32_t)AN.dt / 33);
        d->y = (int16_t)clamp(d->y + vy * (int32_t)AN.dt / 33, -200, AN_H * 16 + 200);
        v = an_l(110 + z * 48) + AN.hit / 8;
        an_line((d->x - vx * 3) * 16, (d->y - vy * 3) * 16, d->x * 16, d->y * 16, v / 2, z > 1 ? 2 : 1);
        an_line((d->x - vx * 3 / 2) * 16, (d->y - vy * 3 / 2) * 16, d->x * 16, d->y * 16, v, z > 1 ? 2 : 1);
        an_line((d->x - vx * 2) * 16, (d->y - vy * 2) * 16, d->x * 16, d->y * 16, v * 2 / 3, 0);
    }
}
/* LOGIC : un vitrail. Chaque carreau vaut X op Y : le vrai XOR, AND ou OR choisi par OPERAT. */
static void an_logic(void)
{
    int32_t i, j, x, y, op = AN.b * 3 / 127;
    uint32_t s = 1u + (uint32_t)AN.note % 7u;
    an_fade(0);
    an_up();
    for (j = 0; j < 13; j++)                            /* (2 px de la 1re et de la dernière rangée dépassent) */
        for (i = 0; i < 30; i++) {
            uint32_t a = (uint32_t)(i < 15 ? 14 - i : i - 15), b = (uint32_t)an_abs(j - 6) + s;
            int32_t q = (int32_t)((((uint32_t)alg_logic_op((uint32_t)op, a, b) & 15u) * 16u + AN.t / 9u) & 255u), v;      /* (la lumière parcourt les 16 valeurs) */
            v = q < 128 ? q * 2 : (255 - q) * 2;
            v = an_l(28 + v * 3 / 4 + (AN.hit >> 3));
            for (y = 0; y < 7; y++)
                for (x = 0; x < 7; x++)
                    an_put(i * 8 + x, j * 8 + y - 2, x == 0 || y == 0 ? v : v * 3 / 4);
        }
}
/* WALSH : un tissu d'ondes carrées. NUMERO change le motif (deux vraies fonctions de Walsh croisées), DANSE le fait glisser */
static uint32_t an_walsh_row(uint32_t n)                /* les 16 signes de la fonction n, un bit chacun (alg_walsh.c, ordre de séquence) */
{
    uint32_t i, j = n ^ (n >> 1), m = 0;
    j = (j >> 3 & 1u) | (j >> 1 & 2u) | (j << 1 & 4u) | (j << 3 & 8u);
    for (i = 0; i < 16u; i++) {
        uint32_t k = i & j;
        k ^= k >> 2;
        m |= ((k ^ k >> 1) & 1u) << i;
    }
    return m;
}
static void an_walsh(void)
{
    uint32_t n = 1u + (uint32_t)AN.a * 14u / 127u, wu = an_walsh_row(n), ww = an_walsh_row(1u + (n + (uint32_t)AN.note) % 7u), s;
    int32_t x, y;
    AN.m.o.p[0] += AN.dt * (uint32_t)(4 + AN.c / 6 + AN.e / 16);
    s = AN.m.o.p[0] >> 8;
    for (y = 0; y < AN_H; y++)
        for (x = 0; x < AN_W; x++) {
            uint32_t u = (uint32_t)(x + y * 2) + s, w = (uint32_t)(x - y * 2 + 512) - s, on = (wu >> (u >> 5 & 15u) ^ ww >> (w >> 5 & 15u)) & 1u;
            int32_t v = on ? 60 + (int32_t)(u & 31u) * 4 + (int32_t)(31u - (w & 31u)) * 2 : 10 + (int32_t)(w & 31u);
            if ((u & 31u) < 2u || (w & 31u) > 29u)      /* le bord de chaque losange */
                v = on ? 225 : 40;
            an_px[y * AN_W + x] = (uint16_t)an_l(v + (on ? AN.hit >> 3 : 0));
        }
}
/* BYTEBEAT : le triangle fractal de la formule « t & (t >> n) », qui défile sans fin */
static void an_byte(void)
{
    int32_t x, y, sh = 5 - AN.b / 43;                   /* DECAL1 : la taille du motif */
    uint32_t T;
    AN.m.o.p[0] += AN.dt * (uint32_t)(5 + AN.e / 12);
    T = AN.m.o.p[0] >> 8;
    an_fade(150);
    an_blur();
    an_up();
    for (y = 0; y < GL_H; y++)
        for (x = 0; x < GL_W; x++) {
            uint32_t X = (uint32_t)(x < 60 ? 59 - x : x - 60), Y = (uint32_t)(GL_H - 1 - y) + T, z = (X & Y) & ((2u << sh) - 1u);
            int32_t v;
            if (z)
                continue;
            v = an_l(235 - (int32_t)((X ^ Y) & 31u) * 5);
            an_put(x * 2, y * 2, v);
            an_put(x * 2 + 1, y * 2, v);
            an_put(x * 2, y * 2 + 1, v);
            an_put(x * 2 + 1, y * 2 + 1, v * 2 / 3);
            if (!((X ^ Y) & 7u))
                an_gput(x, y, v / 3);
        }
}
/* FBAM : un cœur qui respire et pousse des ondes ; BOUCLE les déforme */
static void an_fbam(void)
{
    int32_t k, i, x0 = 0, y0 = 0, wob = 6 + AN.a * 80 / 127;
    AN.m.o.p[0] += AN.dt * (uint32_t)(5 + AN.e / 12);
    an_fade(205);
    an_blur();
    an_up();
    for (k = 0; k < 7; k++) {
        int32_t r = (int32_t)(((uint32_t)k * 9362u + AN.m.o.p[0] * 2u) & 0xFFFFu) >> 8, v = an_s((uint32_t)r * 128u) >> 7;
        v = an_l(v * (300 - r) / 300);
        for (i = 0; i <= 60; i++) {
            uint32_t th = (uint32_t)i * 65536u / 60u;
            int32_t q = 256 + (an_s(th * 3u + (uint32_t)r * 260u + AN.t * 9u) * wob >> 15), x, y;
            q = q * (r + 18) >> 8;
            x = AN_CX * 256 + (an_c(th) * q >> 7) * 47 / 100;
            y = AN_CY * 256 + (an_s(th) * q >> 7) * 20 / 100;
            if (i)
                an_line(x0, y0, x, y, v, 1);
            x0 = x;
            y0 = y;
        }
    }
    an_disc(AN_CX * 256, AN_CY * 256, 6 * 256 + AN.e * 14 + (an_s(AN.t * 40u) >> 7), an_l(256), 1, 0);
    an_disc(AN_CX * 256, AN_CY * 256, 45 * 256, 20 + AN.e / 5, 1, 1);
}
/* FEEDFM : une caméra qui filme son propre écran. L'image d'avant revient, agrandie et tournée : la vraie rétroaction. RETRO la fait dérailler */
static void an_feed(void)
{
    int32_t x, y, i, n = 3 + (AN.note & 3), a = AN.a > 80 ? (AN.a - 80) * ((int32_t)(an_rnd() & 255u) - 128) / 14 : 0;
    int32_t w = 330 + AN.a * 5 + a, cz = (an_c((uint32_t)w) >> 7) * 238 >> 8, sz = (an_s((uint32_t)w) >> 7) * 238 >> 8, r = 10 + (AN.e * 5 >> 8);
    int32_t x0 = 0, y0 = 0;
    AN.m.o.p[0] += AN.dt * (uint32_t)(14 + AN.b / 8);
    for (i = 0; i < GL_W * GL_H; i++)                   /* (l'image nette sert de copie : on la refait juste après) */
        an_px[i] = an_g[i];
    for (y = 0; y < GL_H; y++)
        for (x = 0; x < GL_W; x++) {
            int32_t u = (x - 60) * cz - (y - GL_H / 2) * sz + 60 * 256, v = (x - 60) * sz + (y - GL_H / 2) * cz + GL_H / 2 * 256, U = u >> 8, V = v >> 8, p, q;
            if ((uint32_t)U >= GL_W - 1 || (uint32_t)V >= GL_H - 1) {
                an_g[y * GL_W + x] = 0;
                continue;
            }
            u &= 255;
            v &= 255;
            p = an_px[V * GL_W + U] * (256 - u) + an_px[V * GL_W + U + 1] * u;
            q = an_px[(V + 1) * GL_W + U] * (256 - u) + an_px[(V + 1) * GL_W + U + 1] * u;
            an_g[y * GL_W + x] = (uint8_t)(((p >> 8) * (256 - v) + (q >> 8) * v) * 247 >> 16);
        }
    an_up();
    for (i = 0; i <= n; i++) {
        uint32_t th = AN.m.o.p[0] + (uint32_t)i * 65536u / (uint32_t)n;
        int32_t X = AN_CX * 256 + (an_c(th) * r >> 6), Y = AN_CY * 256 + (an_s(th) * r >> 7);
        if (i) {
            an_line(x0, y0, X, Y, an_l(230), 0);
            an_line(x0, y0, X, Y, 256, 2);
        }
        x0 = X;
        y0 = Y;
    }
}
/* MODFM : une aurore boréale. Les rideaux montent avec INDICE et avec la note, tous ensemble, sans creux */
static void an_modfm(void)
{
    int32_t x, y, k, rise;
    AN.m.o.v[0] = an_ease(AN.m.o.v[0], 10000 + AN.b * 57 + AN.e * 27, 140);
    rise = AN.m.o.v[0] >> 8;                            /* 39 .. 94 px */
    an_fade(0);
    an_up();
    for (k = 0; k < 3; k++)
        for (x = 0; x < AN_W; x++) {
            uint32_t q = (uint32_t)x * (uint32_t)(210 + k * 70) + (uint32_t)k * 21000u;
            int32_t bend = an_s(q + AN.t * (uint32_t)(5 + k * 2)), yb = (87 - k * 12) * 256 + (bend >> 5) + (an_s(q * 3u - AN.t * 7u) >> 6), h, st;
            h = rise * (180 + (an_s(q * 2u + 9000u + AN.t * 4u) >> 9)) >> 8;
            st = 150 + (an_s((uint32_t)x * 2300u + (uint32_t)(bend >> 1) + AN.t * 13u) >> 8) * 100 / 128;
            st = an_l(st * (k == 1 ? 256 : 190) >> 8);
            h = h < 6 ? 6 : h;
            yb >>= 8;
            for (y = 0; y < h; y++) {
                int32_t g = 256 - y * 256 / h;
                an_put(x, yb - y, ((g * g >> 8) + g) * st >> 9);
            }
            an_put(x, yb + 1, st / 2);
            an_put(x, yb + 2, st / 5);
        }
}
/* DSF : un couloir sans fin, chaque cadre plus petit que le précédent dans le même rapport : la suite géométrique de l'algo.
 * BRILLE éclaire le fond */
static void an_dsf(void)
{
    int32_t k, i, f;
    AN.m.o.p[0] += AN.dt * (uint32_t)(10 + AN.e / 7);
    AN.m.o.p[1] += AN.dt * (uint32_t)(4 + AN.c / 8);
    f = (int32_t)(AN.m.o.p[0] >> 2 & 4095u);            /* Q12 d'un cadre */
    an_fade(190);
    an_blur();
    an_up();
    for (k = 13; k >= 0; k--) {
        int32_t z = k * 4096 + 4096 - f, s = alg_exp(clamp(z * 5 / 14, 0, 32767)), v, px = 0, py = 0;     /* e^(-0,36 z) */
        uint32_t w = AN.m.o.p[1] + (uint32_t)(z * (1 + AN.a / 24) >> 3);
        int32_t c = an_c(w), n = an_s(w);
        v = 256 - z * (132 - AN.b) / 14000;
        v = an_l(clamp(v, 24, 256)) * (k ? 256 : f >> 4) >> 8;
        for (i = 0; i < 5; i++) {
            int32_t X = i == 1 || i == 2 ? 1 : -1, Y = i & 2 ? 1 : -1, x, y;
            x = (c * X >> 3) * 5 / 4 - (n * Y >> 4);    /* le cadre penche un peu */
            y = (n * X >> 5) + (c * Y >> 4);
            x = AN_CX * 256 + (x * (s >> 5) >> 7) * 5;
            y = AN_CY * 256 + (y * (s >> 5) >> 7) * 17 / 3;
            if (i)
                an_neon(px, py, x, y, v, k < 3 ? 2 : 1);
            px = x;
            py = y;
        }
    }
    an_disc(AN_CX * 256, AN_CY * 256, 12 * 256, an_l(60 + AN.b), 1, 0);
}
/* VPS : un ruban tordu. Sa lecture avance comme celle de l'algo : vite jusqu'à PLI (HAUTEUR tours), lentement ensuite */
static uint32_t an_vps_ph(uint32_t p, int32_t d, int32_t v)                  /* p, d : 16 bits ; v : tours Q12 */
{
    p &= 0xFFFFu;
    if ((int32_t)p < d)
        return (uint32_t)((int32_t)p * (v >> 2) / (d >> 2) * 16);
    return (uint32_t)(v * 16 + ((int32_t)p - d) / 4 * (4096 - v) / ((65536 - d) >> 2) * 16);
}
static void an_vps(void)
{
    int32_t i, d = (120 + AN.a * 3856 / 127) * 16, v = 1024 + AN.b * 24576 / 127, a1 = 0, b1 = 0, amp = 20 + (AN.e * 20 >> 8);
    AN.m.o.p[0] += AN.dt * (uint32_t)(9 + AN.e / 24);
    an_fade(180);
    an_blur();
    an_up();
    for (i = 0; i <= 120; i++) {
        uint32_t q = an_vps_ph((uint32_t)i * 460u + AN.m.o.p[0], d, v), tw = (uint32_t)i * 260u + AN.t * 6u;
        int32_t a = AN_CY * 256 + (an_c(q) * amp >> 7), b = AN_CY * 256 + (an_c(q + 13000u) * amp >> 7) + (an_s(tw) * 7 >> 7), s;
        s = an_l(70 + an_abs(an_s(q + 6500u) >> 7) / 2);
        an_line(i * 512, a, i * 512, b, s, 1);
        if (i) {
            an_neon((i - 1) * 512, a1, i * 512, a, an_l(250), 2);
            an_line((i - 1) * 512, b1, i * 512, b, an_l(150), 1);
        }
        a1 = a;
        b1 = b;
    }
}
/* FOLD : des montagnes qui se plissent. Le vrai repli, sin(g sin x) : PLIS ajoute des sommets */
static void an_fold(void)
{
    int32_t k, i, y[81], g;
    AN.m.o.v[0] = an_ease(AN.m.o.v[0], 32768 + AN.a * 1100 + AN.e * 200, 90);
    g = AN.m.o.v[0];
    an_fade(0);
    an_up();
    for (k = 0; k < 9; k++) {
        for (i = 0; i <= 80; i++) {
            int32_t u = i * 3 - 120, w = 256 - u * u / 57, s, h;
            w = w * w >> 8;
            s = an_s((uint32_t)(i * 1100 + k * 2600) + AN.t * 9u);
            s = sine_i((uint32_t)mul_wrap(s, g) + ((uint32_t)AN.b << 23));
            h = (s + 32768) >> 5;                       /* 0 .. 2048 : 8 px */
            h = h * (100 + AN.e * 3 / 4) / 100 * w >> 8;
            y[i] = (24 + k * 9) * 256 - h * (4 + an_abs(4 - k) / 2) / 3 + (w >> 1);
        }
        an_ridge(y, 30, an_l(90 + k * 20), 10 + k * 3, k > 5 ? 2 : 1);
    }
}
/* TERRAIN : on survole le vrai relief, sin(x + sin y). RAYON écarte les collines ; la bille est le point qui sonne */
static int32_t an_hill(int32_t x, int32_t z) { return an_s((uint32_t)x + (uint32_t)(an_s((uint32_t)z) * (20 + AN.a / 3) >> 7)); }
static void an_terrain(void)
{
    int32_t k, i, y[81], bx, by, sc = 6 + AN.e / 36;
    AN.m.o.p[0] += AN.dt * (uint32_t)(2 + AN.c / 20 + AN.e / 64);
    an_fade(0);
    an_disc(AN_CX * 256, 25 * 256, 45 * 256, 70 + AN.hit / 4, 1, 1);
    an_up();
    for (k = 11; k >= 0; k--) {
        int32_t d = k * 256 + 512 - (int32_t)(AN.m.o.p[0] & 255u), z = (k - 1 + (int32_t)(AN.m.o.p[0] >> 8)) * 5200, sy = (20 << 8) + 7300000 / (d + 60);
        for (i = 0; i <= 80; i++)
            y[i] = sy - ((an_hill((i * 3 - 120) * (d + 200) / 2, z) >> 4) + 1200) * 256 / (d + 60) * sc / 4;
        an_ridge(y, 34, an_l(clamp(250 - k * 17, 40, 256)), 12 - k, k < 4 ? 2 : 1);
    }
    bx = AN_CX * 256 + (an_c(AN.t * 22u) * (30 + AN.a / 2) >> 7);
    by = 52 * 256 + (an_s(AN.t * 22u * (1u + (uint32_t)AN.b / 26u)) * 13 >> 7);
    an_disc(bx, by, 14 * 256, 90, 1, 0);
    an_disc(bx, by, 4 * 256, 256, 0, 0);
}
/* ADDITIF : 16 pendules, un par harmonique. Ensemble puis décalés : DERIVE les éloigne, EXTINCT. calme d'abord les aigus */
static void an_addi(void)
{
    const alg_addi_t *s = AN.st;
    int32_t k, x0 = 0, y0 = 0, tilt = 256;
    an_fade(226);
    an_up();
    for (k = 0; k < 16; k++) {
        int32_t lv = s ? clamp(s->e[k] >> 12, 0, 4096) >> 4 : 128, a, x = (8 + k * 15) * 256 - 128, y;
        AN.m.o.p[k] += AN.dt * (uint32_t)(24 + k * (2 + AN.a / 26));
        AN.m.o.v[k] = an_ease(AN.m.o.v[k], 40 + (lv * tilt * (90 + (AN.e * 166 >> 8)) >> 16), 120);
        a = AN.m.o.v[k];
        y = AN_CY * 256 + (an_s(AN.m.o.p[k]) * (a * 41 >> 8) >> 7);
        if (k)
            an_line(x0, y0, x, y, an_l(80), 1);
        an_disc(x, y, 12 * 256, a / 3 + 20, 1, 1);
        an_disc(x, y, 700 + a * 4, clamp(a + 90, 0, 256), 0, 0);
        x0 = x;
        y0 = y;
        tilt = tilt * (236 + AN.b / 8) >> 8;
    }
}
/* VOSIM : la bouche lumineuse d'un robot. BOSSES fait les bosses, CHUTE les éteint vers les bords ; elle parle avec les notes */
static void an_vosim(void)
{
    int32_t k, j, x, y, dec = 256, talk;
    if (AN.m.o.v[15] <= 0) {
        AN.m.o.v[15] = 70 + (int32_t)(an_rnd() % 90u);
        AN.m.o.v[14] = 120 + (int32_t)(an_rnd() % 136u);
    }
    AN.m.o.v[15] -= (int32_t)AN.dt;
    talk = AN.m.o.v[14] * AN.e >> 8;
    an_fade(170);
    an_blur();
    an_up();
    for (k = 0; k < 15; k++) {
        int32_t b = an_abs(an_s((uint32_t)k * (uint32_t)(1700 + AN.b * 45) + 12000u - AN.t * 14u)) >> 7, h, n;
        static int16_t sm[15];
        if (AN.born)
            sm[k] = 0;
        h = (b * dec >> 8) * talk >> 8;
        sm[k] = (int16_t)an_ease(sm[k], h * 44 / 256 * 16, h * 44 / 256 * 16 > sm[k] ? 30 : 110);
        n = 1 + (sm[k] >> 4) / 4;
        dec = dec * (250 - AN.c / 5) >> 8;
        for (j = 0; j < n; j++) {
            int32_t v = an_l(clamp(130 + j * 126 / 10, 0, 256));
            for (y = 0; y < 3; y++)
                for (x = 0; x < 6; x++) {
                    an_put(120 + k * 8 + 1 + x, 51 + j * 4 + y, v);
                    an_put(119 - k * 8 - 1 - x, 51 + j * 4 + y, v);
                    if (j) {
                        an_put(120 + k * 8 + 1 + x, 51 - j * 4 + y, v);
                        an_put(119 - k * 8 - 1 - x, 51 - j * 4 + y, v);
                    }
                }
        }
        an_disc((120 + k * 8 + 4) * 256, 52 * 256, (n * 4 + 6) * 256, 34, 1, 1);
        an_disc((119 - k * 8 - 4) * 256, 52 * 256, (n * 4 + 6) * 256, 34, 1, 1);
    }
}
/* CROISEE : une bouche. Elle s'ouvre autant que le son est fort (AN.out) et se ferme avec lui ; VOYELLE lui donne sa forme (ou, o, a, é, i, balayage compris).
 * Le souffle qui en sort est la MATIERE : des filets de vent, des éclats de métal, des braises qui montent. Il part en 8 rayons de chaque côté,
 * un par vrai filtre (le grave en bas, l'aigu en haut), aussi forts que lui ; NET les sépare ou les brouille */
static void an_cross(void)
{
    static const uint8_t W[5] = {17, 26, 40, 52, 60}, H[5] = {15, 24, 30, 18, 9};      /* demi-largeur et demi-hauteur ouverte, px */
    int32_t i, k, x, top = 1, op, w, h, th, dt = (int32_t)AN.dt, mt = AN.c * 2, py[4] = {0};
    i = clamp(AN.a * 4 / 127, 0, 3);
    k = AN.a * 4 * 256 / 127 - i * 256;
    AN.m.m.w = an_ease(AN.m.m.w, W[i] * 256 + (W[i + 1] - W[i]) * k, 60);
    AN.m.m.h = an_ease(AN.m.m.h, H[i] * 256 + (H[i + 1] - H[i]) * k, 60);
    /* la force du son, là, maintenant : filtre, balayage et craquements compris. À moitié en racine : un son faible se voit encore */
    AN.m.m.max = AN.out > AN.m.m.max ? AN.out : an_ease(AN.m.m.max, 1500, 6000);
    op = clamp(AN.out * 16 / (AN.m.m.max / 16 + 1), 0, 256);
    op = (op + an_sqrt((uint32_t)op * 256u)) / 2;
    op = AN.m.m.open = an_ease(AN.m.m.open, op, op > AN.m.m.open ? 40 : 90);
    for (k = 0; AN.st && k < ALG_NBAND; k++)
        top = alg_cross_view[k] > top ? alg_cross_view[k] : top;
    an_fade(205);
    an_blur();
    w = AN.m.m.w >> 8;
    h = (AN.m.m.h >> 4) * op >> 12;
    an_disc(AN_CX * 256, AN_CY * 256, (w / 2 + 26) * 256, op / 10, 1, 1);
    an_up();
    for (i = 0; i < 48; i++) {                          /* le souffle : positions Q4 autour du centre */
        an_dot_t *d = &AN.m.m.d[i];
        int32_t v, x0, y0, x1, y1, kind = (i * 37 & 63) + 32;              /* 32 .. 95 : à partir de quelle MATIERE ce point change */
        k = i & 7;
        if (!AN.m.m.f[i]) {
            uint32_t th16;
            int32_t e = AN.st ? an_sqrt((uint32_t)(clamp(alg_cross_view[k], 0, top) * 64 / (top / 1024 + 1))) : 128, sp;
            if ((int32_t)(an_rnd() & 1023u) >= op * 2)  /* pas de son, pas de souffle */
                continue;
            th16 = (uint32_t)((k * 2 - 7) * 1500 + ((int32_t)(an_rnd() & 4095u) - 2048) * (150 - AN.b) / 64);
            sp = 50 + (int32_t)(an_rnd() & 31u) + op / 4;                                      /* Q4 px par 33 ms */
            d->vx = (int16_t)((an_c(th16) >> 7) * sp >> 7);
            d->vy = (int16_t)(-(an_s(th16) >> 7) * sp >> 8);
            if (i & 8)
                d->vx = (int16_t)-d->vx;
            d->x = (int16_t)((i & 8 ? -w : w) * 10);
            d->y = (int16_t)(d->vy * h / 8);
            AN.m.m.f[i] = (uint8_t)clamp(60 + e, 60, 250);
        }
        v = AN.m.m.f[i];
        x0 = AN_CX * 256 + d->x * 16;
        y0 = AN_CY * 256 + d->y * 16;
        if (mt / 2 > 64 && mt / 2 - 32 >= kind)         /* le feu monte */
            d->vy = (int16_t)(d->vy - 5 * dt / 33);
        d->x = (int16_t)clamp(d->x + d->vx * dt / 33, -2400, 2400);
        d->y = (int16_t)clamp(d->y + d->vy * dt / 33, -1000, 1000);
        AN.m.m.f[i] = (uint8_t)(an_abs(d->x) > 124 * 16 || an_abs(d->y) > 56 * 16 ? 0 : clamp(v - 6 * dt / 33, 0, 255));
        x1 = AN_CX * 256 + d->x * 16;
        y1 = AN_CY * 256 + d->y * 16;
        if (mt / 2 + 32 < kind) {                       /* le vent : un filet qui ondule */
            y1 += an_s((uint32_t)d->x * 40u + AN.t * 30u) >> 5;
            y0 += an_s((uint32_t)d->x * 40u - 4000u + AN.t * 30u) >> 5;
            an_line(x0 - (x1 - x0) * 2, y0 - (y1 - y0) / 2, x1, y1, v * 3 / 4, 1);
            an_line(x0, y0, x1, y1, v / 2, 0);
        } else if (mt / 2 - 32 < kind) {                /* le métal : un éclat droit, qui scintille */
            an_line(x0 - (x1 - x0), y0 - (y1 - y0), x1, y1, v, 1);
            if ((an_rnd() & 7u) == 0)
                an_star(x1 >> 8, y1 >> 8, 4, 256);
        } else {                                        /* le feu : une braise */
            an_disc(x1, y1, 260 + v, v - (int32_t)(an_rnd() & 63u) * v / 128, 0, 0);
            an_disc(x1, y1, 5 * 256, v / 2, 1, 1);
        }
    }
    th = 11 * 256 + AN.hit * 2;                          /* l'épaisseur des lèvres, Q8 */
    for (x = -(w + 7); x <= w + 7; x++) {
        int32_t o = 256 - x * x * 256 / ((w + 7) * (w + 7)), in = an_abs(x) < w ? 256 - x * x * 256 / (w * w) : 0, y[4], j, s;
        o = (an_sqrt((uint32_t)o * 256u) + o) / 2;      /* entre le cercle et la parabole */
        in = (an_sqrt((uint32_t)in * 256u) + in) / 2 * h;
        s = 7 - an_abs(x);                              /* le creux de la lèvre du haut */
        y[1] = AN_CY * 256 - in;
        y[2] = AN_CY * 256 + in;
        y[0] = y[1] - (th * o >> 8) + (s > 0 ? s * 110 : 0);
        y[3] = y[2] + (th * o * 5 >> 10);
        for (j = y[1] >> 8; j <= y[2] >> 8; j++) {      /* dedans : le noir, les dents du haut, la langue */
            int32_t up = j - (AN_CY - h), tw = w / 5 + 2, tl = (x + w) * 4 / tw & 3, tg = AN_CY + h - j - h * 2 / 3 + x * x * h / (w * w), v = 6;
            if (up < 3 + h / 3 && in > 4 * 256 && tl)
                v = an_l(245 - up * 4);
            else if (tg < 0 && h > 6)
                v = an_l(clamp(40 - tg * 8, 40, 110));
            an_px[clamp(j, 0, AN_H - 1) * AN_W + AN_CX + x] = (uint16_t)v;
        }
        for (j = 0; j < 4; j += 2) {
            int32_t a = y[j] >> 8, b = y[j + 1] >> 8, r;
            for (r = a < 0 ? 0 : a; r <= b && r < AN_H; r++)
                an_px[r * AN_W + AN_CX + x] = (uint16_t)an_l(95 + 75 * (j ? b - r : r - a) / (b - a + 1));
        }
        if (x > -(w + 7))
            for (j = 0; j < 4; j++)
                if (j == 0 || j == 3 || an_abs(x) <= w) {
                    int32_t in2 = j == 1 || j == 2;
                    an_line((AN_CX + x - 1) * 256, py[j], (AN_CX + x) * 256, y[j], in2 ? an_l(200) : an_l(230), 1);
                    if (in2)
                        an_line((AN_CX + x - 1) * 256, py[j], (AN_CX + x) * 256, y[j], 20 + op / 8, 0);
                }
        for (j = 0; j < 4; j++)
            py[j] = y[j];
    }
}
/* GENDYN : un arc électrique. Ses sommets sont les vrais points de l'onde, qui bougent au hasard ; PAS le rend nerveux */
static void an_gendyn(void)
{
    const alg_gendyn_t *s = AN.st;
    int32_t n = clamp(3 + AN.c / 10, 3, 15), i, k, j;
    an_fade(170);
    an_blur();
    an_up();
    for (k = 2; k >= 0; k--) {
        int32_t x0 = 8 * 256, y0 = AN_CY * 256, jit = (k ? 1500 : 500) + AN.a * 10 + AN.e * 5;
        for (i = 1; i <= n + 1; i++) {
            int32_t x1 = (8 + 224 * i / (n + 1)) * 256, y1 = AN_CY * 256, px = x0, py = y0;
            if (i <= n && s)
                y1 += (s->amp[i - 1] * (14 + (AN.e * 27 >> 8)) >> 7) * (3 - k) / 3;
            AN.m.o.v[i - 1] = k ? AN.m.o.v[i - 1] : an_ease(AN.m.o.v[i - 1], y1, 70);
            y1 = k ? y1 : AN.m.o.v[i - 1];
            for (j = 1; j <= 4; j++) {
                int32_t x = x0 + (x1 - x0) * j / 4, y = y0 + (y1 - y0) * j / 4;
                if (j < 4) {
                    y += ((int32_t)(an_rnd() & 1023u) - 512) * jit >> 10;
                    x += (int32_t)(an_rnd() & 511u) - 256;
                }
                an_line(px, py, x, y, k ? an_l(70) : 256, k ? 1 : 2);
                an_line(px, py, x, y, k ? 30 : an_l(200), 0);
                px = x;
                py = y;
            }
            if (!k && i <= n)
                an_disc(x1, y1, 500 + AN.hit * 3, 256, 0, 0);
            x0 = x1;
            y0 = y1;
        }
    }
    for (k = 8; k <= 232; k += 224) {
        an_disc(k * 256, AN_CY * 256, 5 * 256, 256, 0, 0);
        an_disc(k * 256, AN_CY * 256, 24 * 256, 90 + AN.hit / 3, 1, 1);
    }
}
/* RUNGLER : le vrai registre de 8 bits, coup d'horloge après coup d'horloge. On voit la séquence se répéter, presque */
static void an_rungler(void)
{
    uint8_t *h = AN.m.reg.reg, now = AN.st ? ((const alg_rung_t *)AN.st)->reg : 0;
    int32_t i, j;
    AN.m.reg.wait += (int32_t)AN.dt;
    if (AN.born)
        for (i = 0; i < 32; i++)
            h[i] = (uint8_t)(an_rnd() & an_rnd());
    if ((now != h[0] && AN.m.reg.wait > 85) || AN.m.reg.wait > 900) {
        for (i = 31; i; i--)
            h[i] = h[i - 1];
        h[0] = now;
        AN.m.reg.wait = 0;
        AN.m.reg.off += 12 * 256;
    }
    AN.m.reg.off = an_ease(AN.m.reg.off, 0, 70);
    an_fade(150);
    an_blur();
    an_up();
    for (i = 0; i < 24; i++)
        for (j = 0; j < 8; j++) {
            int32_t x = 231 * 256 - i * 12 * 256 + AN.m.reg.off, y = (8 * 256 + j * 12 * 256), on = h[i] >> j & 1, v = an_l(250 - i * 8);
            if (!on) {
                an_disc(x, y, 300, 60, 0, 0);
                continue;
            }
            an_disc(x, y, i ? 1150 : 1350, i ? v : 256, 0, 0);
            if (i < 8)
                an_disc(x, y, 9 * 256, (i ? 60 : 200) - i * 6, 1, 1);
        }
}
/* PULSAR : l'étoile qui tourne et balaie le ciel. TRAINS règle sa vitesse, TROUS éteint des battements ; elle éclate à chaque note */
static void an_pulsar(void)
{
    int32_t i, c, s, k, f;
    uint32_t was = AN.m.o.p[0];
    AN.m.o.p[0] += AN.dt * (uint32_t)(16 + AN.a / 2);
    c = an_c(AN.m.o.p[0]);
    s = an_s(AN.m.o.p[0]);
    if (((was + 49152u) ^ (AN.m.o.p[0] + 49152u)) >> 15 & 1u && (int32_t)(an_rnd() % 160u) >= AN.c)          /* le faisceau passe devant nous */
        for (i = 3; i >= 0; i--)
            AN.m.o.v[i + 1] = i ? AN.m.o.v[i] : 1;
    an_fade(195);
    an_up();
    for (i = 0; i < 34; i++) {                          /* le ciel */
        int32_t q = 90 + (an_s((uint32_t)i * 9973u + AN.t * (uint32_t)(9 + i % 7)) >> 9);
        an_put(i * 97 % 239, i * 53 % 99, i % 5 ? q : q + 90);
    }
    for (k = 1; k < 5; k++)                             /* les ondes des derniers battements */
        if (AN.m.o.v[k]) {
            int32_t r = AN.m.o.v[k], x0 = 0, y0 = 0;
            for (i = 0; i <= 48; i++) {
                int32_t x = AN_CX * 256 + (an_c((uint32_t)i * 1365u) * r >> 7), y = AN_CY * 256 + (an_s((uint32_t)i * 1365u) * r >> 9) * 9 / 8;
                if (i)
                    an_line(x0, y0, x, y, an_l(clamp(200 - r * 3 / 2, 0, 256)), 1);
                x0 = x;
                y0 = y;
            }
            AN.m.o.v[k] = r > 130 ? 0 : r + 1 + (int32_t)AN.dt / 9;
        }
    for (k = -1; k < 2; k += 2)
        for (i = -3; i <= 3; i++) {
            int32_t x = AN_CX * 256 + k * ((c * 140 >> 7) - s * i / 26), y = AN_CY * 256 + k * ((s * 39 >> 7) + c * i / 9), v = an_l(200 - an_abs(i) * 45);
            an_line(AN_CX * 256, AN_CY * 256, x, y, v / 2, 0);
            if (!i)
                an_line(AN_CX * 256, AN_CY * 256, x, y, v, 1);
        }
    f = an_abs(s) >> 7;
    f = f * f >> 8;
    an_disc(AN_CX * 256, AN_CY * 256, 9 * 256 + f * 14 + AN.hit * 12, an_l(230), 1, 0);
    an_disc(AN_CX * 256, AN_CY * 256, 5 * 256, 256, 0, 0);
}
/* BANDES : le sable sur une plaque qui vibre (figures de Chladni). Chaque note et chaque MATIERE dessinent une autre figure */
static void an_modes(void)
{
    static const uint8_t MODE[8][2] = {{1, 3}, {2, 4}, {1, 5}, {3, 4}, {2, 5}, {1, 4}, {3, 5}, {2, 3}};
    const uint8_t *q = MODE[(AN.note + (AN.a >> 5) * 3) & 7];
    int16_t cx[2][GL_W], cy[2][GL_H];
    int32_t x, y, k, th;
    for (k = 0; k < 2; k++) {
        if (AN.born)
            AN.m.o.v[k] = q[k] * 256;
        AN.m.o.v[k] = an_ease(AN.m.o.v[k], q[k] * 256, 150);
        for (x = 0; x < GL_W; x++)
            cx[k][x] = (int16_t)an_c((uint32_t)((2 * x + 1 - GL_W) * AN.m.o.v[k] * 9 / 8));
        for (y = 0; y < GL_H; y++)
            cy[k][y] = (int16_t)an_c((uint32_t)((2 * y + 1 - GL_H) * AN.m.o.v[k] * 9 / 8));
    }
    th = 900 + AN.e * 5 + (an_s(AN.t * 60u) >> 8) * AN.hit / 256;     /* la figure frémit quand on frappe */
    for (y = 0; y < GL_H; y++)
        for (x = 0; x < GL_W; x++) {
            int32_t f = an_abs((cx[0][x] * cy[1][y] >> 15) - (cx[1][x] * cy[0][y] >> 15)) >> 5, v;
            v = clamp(256 - f * th / 2048, 0, 256);
            v = (v * v >> 8) + (f * 26 >> 11);
            an_g[y * GL_W + x] = (uint8_t)clamp(an_l(v), 0, 255);
        }
    an_up();
    for (k = 0; k < 70; k++) {                          /* les grains : ils restent là où la plaque ne bouge pas */
        x = (int32_t)(an_rnd() % GL_W);
        y = (int32_t)(an_rnd() % GL_H);
        if (an_g[y * GL_W + x] > 150)
            an_star(x * 2, y * 2, k & 1, 256);
    }
}
/* KARPLUS : une harpe. Chaque note pince une corde, elle vibre et s'éteint selon TENUE */
static void an_string(void)
{
    int32_t k, i, c;
    if (AN.hit == 256)
        AN.m.o.v[(uint32_t)AN.note * 3u % 7u] = 256;
    an_fade(190);
    an_blur();
    an_up();
    for (k = 0; k < 7; k++) {
        int32_t a = AN.m.o.v[k], y = (8 + k * 14) * 256, n = a > 6 ? 5 : 1;
        for (c = 0; c < n; c++) {
            int32_t x0 = 0, y0 = y, q = a * (an_c(AN.t * 70u + (uint32_t)c * 7000u) >> 7) >> 8, r = a * a / 256 * (an_c(AN.t * 190u + (uint32_t)c * 9000u) >> 7) >> 9;
            for (i = 1; i <= 40; i++) {
                int32_t Y = y + (an_s((uint32_t)i * 819u) >> 7) * q / 256 * 11 + (an_s((uint32_t)i * 2458u) >> 7) * r / 256 * 9;
                an_line(x0, y0, i * 1536, Y, n == 1 ? 80 : 90 + a / 2, n == 1 || c ? 1 : 2);
                if (!c && a > 6)
                    an_line(x0, y0, i * 1536, Y, a / 2, 0);
                x0 = i * 1536;
                y0 = Y;
            }
        }
        if (a > 200)
            an_disc((60 + k * 18) * 256, y, 9 * 256, a, 1, 0);
        AN.m.o.v[k] = a - (a * (int32_t)AN.dt / (180 + AN.b * 9)) - (a > 0);
    }
}
/* MESH : la peau d'un tambour vue de côté. Le coup part du centre et court jusqu'au bord ; TENSION accélère l'onde */
static void an_skin(void)
{
    int32_t j, i, A;
    AN.m.o.v[0] = AN.hit == 256 ? 256 : AN.m.o.v[0] - AN.m.o.v[0] * (int32_t)AN.dt / (260 + AN.a * 6);
    AN.m.o.p[0] += AN.dt * (uint32_t)(90 + AN.b);
    A = AN.m.o.v[0];
    an_fade(190);
    an_blur();
    an_up();
    for (j = 11; j > 0; j--) {
        int32_t x0 = 0, y0 = 0, z = 0, v;
        if (j < 11)
            z = an_s(AN.m.o.p[0] - (uint32_t)j * 9000u) * (A * (12 - j) / 12) >> 11;                     /* Q8, 16 px au plus */
        v = j == 11 ? an_l(250) : an_l(70 + an_abs(z) / 16);
        for (i = 0; i <= 48; i++) {
            int32_t x = AN_CX * 256 + (an_c((uint32_t)i * 1365u) * j * 10 >> 7), y = 54 * 256 + (an_s((uint32_t)i * 1365u) * j * 10 / 3 >> 7) - z;
            if (i && j == 11) {
                an_neon(x0, y0, x, y, v, 2);
                an_line(x0, y0 + 1500, x, y + 1500, i <= 24 ? v / 2 : 0, 1);
            } else if (i)
                an_neon(x0, y0, x, y, v, z > 900 ? 2 : 1);
            x0 = x;
            y0 = y;
        }
    }
    an_disc(AN_CX * 256, 54 * 256, 45 * 256, AN.hit / 7, 1, 1);
}
/* PHISEM : des grains secoués dans un bol. DENSITE = leur nombre ; ils sautent avec la vraie énergie de la secousse, et brillent en se cognant */
static void an_grains(void)
{
    int32_t i, n = 14 + AN.a * 34 / 127, en = AN.st ? ((const alg_phisem_t *)AN.st)->e >> 7 : 0;
    en = AN.e ? en : 0;
    an_fade(205);
    an_up();
    for (i = 0; i < n; i++) {
        an_dot_t *d = &AN.m.d.d[i];
        int32_t fl, q = (int32_t)AN.dt * 8, r = 1 + i % 3;
        if (AN.born) {
            d->x = (int16_t)((an_rnd() % 220u + 10u) * 16u);
            d->y = 80 * 16;
        }
        d->vy = (int16_t)(d->vy + q / 33 + 1);
        d->x = (int16_t)(d->x + d->vx * q / 264);
        d->y = (int16_t)(d->y + d->vy * q / 264);
        fl = (d->x / 16 - 120) * (d->x / 16 - 120) / 16;                                                     /* le fond du bol, Q4 */
        fl = 94 * 16 - fl * 13 / 10;
        AN.m.d.f[i] = (uint8_t)(AN.m.d.f[i] * 200 >> 8);
        if (d->y > fl) {
            d->y = (int16_t)fl;
            if (d->vy > 30)
                AN.m.d.f[i] = 255;
            d->vx = (int16_t)(d->vx * 3 / 4 - (d->x / 16 - 120) / 12);
            d->vy = (int16_t)(-d->vy * 2 / 5);
            if ((int32_t)(an_rnd() & 255u) < en) {
                d->vy = (int16_t)(-(int32_t)(43u + an_rnd() % 101u));
                d->vx = (int16_t)(d->vx + (int32_t)(an_rnd() % 90u) - 45);
            }
        }
        if (d->y < 16) {
            d->y = 16;
            d->vy = (int16_t)(-d->vy / 2);
        }
        d->x = (int16_t)clamp(d->x, 32, 236 * 16);
        an_disc(d->x * 16, d->y * 16, 200 + r * 130, an_l(130 + r * 40), 0, 0);
        an_disc(d->x * 16, d->y * 16, (3 + r) * 256, 50 + AN.m.d.f[i] / 2, 1, 1);
        if (AN.m.d.f[i] > 50)
            an_star(d->x / 16, d->y / 16, 1 + AN.m.d.f[i] / 50, AN.m.d.f[i]);
    }
}
/* SUBHARM : la mer. En haut la note ; dessous, des vagues 2, 3, 4 fois plus longues et plus lentes : les vrais diviseurs */
static void an_divs(void)
{
    int32_t k, i, y[81];
    an_fade(0);
    an_disc(AN_CX * 256, 27 * 256, 52 * 256, 60 + AN.e / 5, 1, 1);
    an_up();
    an_disc(AN_CX * 256, 27 * 256, 21 * 256, an_l(200), 0, 0);
    for (k = 0; k < 6; k++) {
        int32_t d = AN.st && k < (int32_t)ALG_NSUB ? clamp(alg_sub_view[k * 2], 1, 14) : k + 1, am = AN.st && k < (int32_t)ALG_NSUB ? alg_sub_view[k * 2 + 1] >> 4 : 0;
        AN.m.o.v[k] = an_ease(AN.m.o.v[k], am, 200);
        AN.m.o.p[k] += AN.dt * 90u / (uint32_t)(d + 1);
        for (i = 0; i <= 80; i++) {
            int32_t s = an_s((uint32_t)(i * 5600 / d) + AN.m.o.p[k] + (uint32_t)k * 11000u) + (an_s((uint32_t)(i * 2100 / d) - AN.m.o.p[k] / 2u) >> 1);
            y[i] = (37 + k * 11) * 256 - (s >> 8) * (300 + AN.m.o.v[k] * (5 + k) / 2 + AN.e) / 128;
        }
        an_ridge(y, 45, an_l(90 + AN.m.o.v[k] * 150 / 256), 46 + k * 7, AN.m.o.v[k] > 90 ? 2 : 1);
    }
}
/* LORENZ : le papillon entier, tracé par deux lucioles ; le point blanc est le vrai pilote de la nappe, bien plus lent */
static void an_butterfly(void)
{
    int32_t i, k, n = clamp((int32_t)AN.dt * (60 + AN.a) / 1000, 2, 10), X, Y;
    n = AN.born ? 320 : n;                              /* à l'arrivée, le papillon est déjà là */
    if (AN.born)
        for (k = 0; k < 2; k++) {
            AN.m.lz.x[k] = (k ? -1 : 12) << 20;
            AN.m.lz.y[k] = (k ? 3 : 2) << 20;
            AN.m.lz.z[k] = (34 - k * 19) << 20;
        }
    an_fade(251);
    an_up();
    for (; n; n--, AN.m.lz.n++)
        for (k = 0; k < 2; k++) {
            int32_t x = AN.m.lz.x[k] >> 12, y = AN.m.lz.y[k] >> 12, z = AN.m.lz.z[k] >> 12, j = (int32_t)(AN.m.lz.n % 40u);      /* les équations d'alg_lorenz.c */
            AN.m.lz.x[k] += (10 * (y - x) * 400) >> 4;
            AN.m.lz.y[k] += ((((x * ((28 * 256 - z) >> 2)) >> 6) - y) * 400) >> 4;
            AN.m.lz.z[k] += ((((x * (y >> 2)) >> 6) - z * 8 / 3) * 400) >> 4;
            X = AN_CX * 16 + x * 110 / 325;
            Y = 99 * 16 - z * 96 / 770;
            if (AN.m.lz.n) {
                i = (j + 39) % 40;
                an_line(AN.m.lz.px[k][i] * 16, AN.m.lz.py[k][i] * 16, X * 16, Y * 16, k ? 95 : 140, 0);
            }
            AN.m.lz.px[k][j] = (int16_t)X;
            AN.m.lz.py[k][j] = (int16_t)Y;
        }
    for (k = 0; k < 2; k++) {
        int32_t c = (int32_t)(AN.m.lz.n < 40u ? AN.m.lz.n : 40u);
        for (i = 1; i < c; i++) {
            uint32_t p = (AN.m.lz.n - (uint32_t)c + (uint32_t)i - 1u) % 40u, q = (p + 1u) % 40u;
            an_line(AN.m.lz.px[k][p] * 16, AN.m.lz.py[k][p] * 16, AN.m.lz.px[k][q] * 16, AN.m.lz.py[k][q] * 16, an_l(i * 6), i > 26 ? 2 : 1);
        }
    }
    X = AN_CX * 256 + (alg_lz.x >> 12) * 110 / 325 * 16;
    Y = 99 * 256 - (alg_lz.z >> 12) * 96 / 770 * 16;
    an_disc(X, Y, 13 * 256, 110 + AN.e / 4, 1, 0);
    an_disc(X, Y, 3 * 256, 256, 0, 0);
}
/* LENIA : les vraies créatures, vues de près au microscope ; l'image dérive lentement (leur monde se referme sur lui-même) */
static void an_cells(void)
{
    const int16_t *g = alg_len.g[alg_len.cur & 1u];
    int32_t x, y, ox = (int32_t)(AN.t / 20u % (24u * 256u)), oy = (int32_t)(AN.t / 47u % (24u * 256u));
    for (y = 0; y < GL_H; y++) {
        int32_t v = y * 80 + oy, j = (v >> 8) % 24 * 24, j1 = ((v >> 8) + 1) % 24 * 24;
        v &= 255;
        for (x = 0; x < GL_W; x++) {
            int32_t u = x * 80 + ox, i = (u >> 8) % 24, i1 = i == 23 ? 0 : i + 1, q;
            u &= 255;
            q = ((g[j + i] * (256 - u) + g[j + i1] * u) >> 8) * (256 - v) + ((g[j1 + i] * (256 - u) + g[j1 + i1] * u) >> 8) * v;
            q >>= 12;                                   /* 0 .. 256 */
            q = clamp((q - 20) * 5 / 4, 0, 255);
            an_g[y * GL_W + x] = (uint8_t)((an_g[y * GL_W + x] * 2 + (an_l(q))) / 3);
        }
    }
    an_up();
}
/* LARSEN : l'enceinte à gauche, le micro à droite, et leurs ondes qui se croisent. Plus l'harmonique qui siffle est haute, plus elles sont serrées */
static void an_howl(void)
{
    const alg_larsen_t *s = AN.st;
    int32_t x, y, h = alg_larsen_h(alg_lv(AN.a << 8), alg_lv(AN.c << 8), s ? s->lfo : 0u), k, t;
    uint16_t d[GL_W];
    AN.m.o.v[0] = an_ease(AN.m.o.v[0], 1500 + h / 14, 120);
    AN.m.o.p[0] += AN.dt * (uint32_t)(50 + AN.b / 2);
    k = AN.m.o.v[0];                                    /* angle par cellule : une onde fait 43 à 7 cellules */
    t = 60 + (AN.e * 3 >> 2);
    for (y = 0; y < GL_H / 2; y++) {
        int32_t dy = (GL_H / 2 - y) * 16 - 8;
        for (x = 0; x < GL_W; x++)
            d[x] = (uint16_t)an_sqrt((uint32_t)((x * 16 - 64) * (x * 16 - 64) + dy * dy));                    /* Q4 */
        for (x = 0; x < GL_W; x++) {
            int32_t a = d[x], b = d[GL_W - 1 - x], q, v;
            q = (an_s((uint32_t)(a * k >> 4) - AN.m.o.p[0]) >> 8) * (2600 - a) / 2600 + (an_s((uint32_t)(b * k >> 4) - AN.m.o.p[0]) >> 8) * (2600 - b) / 2600;
            v = q > 0 ? q * q >> 7 : 0;
            v = clamp(6 + (v * t >> 8), 0, 255);
            an_g[y * GL_W + x] = an_g[(GL_H - 1 - y) * GL_W + x] = (uint8_t)v;
        }
    }
    an_up();
    for (x = 0; x < 2; x++) {
        int32_t X = (x ? 231 : 8) * 256;
        an_disc(X, AN_CY * 256, 12 * 256 + AN.e * 8, 200, 1, 0);
        an_disc(X, AN_CY * 256, 4 * 256 + AN.hit * 2, 256, 0, 0);
    }
}
/* SYRINX : un oiseau qui écrit son chant en volant. GESTE dessine la syllabe : hauteur = la tension de la gorge, épaisseur = le souffle */
static void an_bird(void)
{
    const alg_syrinx_t *s = AN.st;
    int32_t i, a = alg_lv(AN.a << 8), m = a < 512 ? a : 512, y = AN_CY, w = 0, fl, X = 200 * 256, Y;
    if (AN.born)
        for (i = 0; i < 120; i++)
            AN.m.trail.y[i] = AN_CY;
    if (s && AN.b > 1) {
        AN.m.trail.p += AN.dt * (uint32_t)(24 + AN.b);   /* le geste de l'oiseau, au ralenti : à la vraie vitesse on ne le lirait pas */
        y = AN_CY - ((an_c(AN.m.trail.p + ((uint32_t)a << 4)) >> 8) * m / 512 * 31 >> 7);
        w = an_c(AN.m.trail.p) > -8000 ? (an_c(AN.m.trail.p) + 8000) / 640 * AN.e >> 8 : 0;                             /* 0 .. 64 : 4 px en Q4 */
    } else if (s)
        w = AN.e / 5;
    for (i = 0; i < 101; i++) {
        AN.m.trail.y[i] = AN.m.trail.y[i + 1];
        AN.m.trail.w[i] = AN.m.trail.w[i + 1];
    }
    AN.m.trail.at = an_ease(AN.born ? AN_CY * 256 : AN.m.trail.at, y * 256, 60);
    y = AN.m.trail.at >> 8;
    AN.m.trail.y[100] = (uint8_t)y;
    AN.m.trail.w[100] = (uint8_t)w;
    an_fade(170);
    an_blur();
    an_up();
    for (i = 1; i <= 100; i++) {
        int32_t q = AN.m.trail.w[i], v = an_l(70 + i * 9 / 5), y0 = AN.m.trail.y[i - 1] * 256, y1 = AN.m.trail.y[i] * 256, k;
        if (q < 4) {
            an_line((i - 1) * 512, y0, i * 512, y1, 34, 1);
            continue;
        }
        for (k = -q; k <= q; k += 12)
            an_line((i - 1) * 512, y0 + k * 12, i * 512, y1 + k * 12, v, 1);
        an_line((i - 1) * 512, y0, i * 512, y1, v / 2, 0);
    }
    fl = an_s(AN.t * (uint32_t)(150 + AN.e / 2)) >> 4;  /* les ailes, Q8 : 8 px */
    Y = y * 256;
    an_disc(X, Y, 20 * 256, 60, 1, 0);
    for (i = -1; i < 2; i += 2) {
        an_line(X, Y, X + i * 9 * 256, Y - fl - 4 * 256, 256, 2);
        an_line(X + i * 9 * 256, Y - fl - 4 * 256, X + i * 19 * 256, Y - fl / 3 + (i < 0 ? 256 : 0), 256, 2);
    }
    an_disc(X + 256, Y, 3 * 256, 256, 0, 0);
}
/* RESSORT : le ressort. Le coup court le long des spires, les aigus devant : elles se serrent puis se détendent */
static void an_coil(void)
{
    int32_t i, x0 = 0, y0 = 0, fr, A, disp = 40 + AN.a / 2;
    AN.m.o.v[0] = AN.hit == 256 ? 256 : AN.m.o.v[0] - AN.m.o.v[0] * (int32_t)AN.dt / (300 + AN.b * 14);
    AN.m.o.p[0] = AN.hit == 256 ? 0u : AN.m.o.p[0] + AN.dt * (uint32_t)(420 - AN.c * 2);
    A = AN.m.o.v[0];
    fr = (int32_t)(AN.m.o.p[0] >> 8);                   /* le front de l'onde, en 1/240 de la longueur */
    an_fade(180);
    an_blur();
    an_up();
    for (i = 0; i <= 288; i++) {
        int32_t u = i * 240 / 288, d = fr % 480, q, x, y, z;
        uint32_t th = (uint32_t)i * 3200u + AN.t * 3u;
        d = (d > 240 ? 480 - d : d) - u;                /* il rebondit au bout */
        q = d > 0 && d < 160 ? an_s((uint32_t)(d * d / 2 * disp + d * 500)) * (160 - d) / 160 : 0;      /* le « piou » : de plus en plus serré */
        x = u * 256 + (an_c(th) * 7 >> 7) + (q * A >> 12);
        z = an_c(th);
        y = AN_CY * 256 + ((an_s(th) >> 3) * (30 + (an_abs(q) * A >> 20)) >> 4);
        if (i)
            an_line(x0, y0, x, y, an_l(clamp(190 + (z >> 8) / 2 + (an_abs(q) * A >> 17), 30, 256)), z > 0 ? 2 : 1);
        if (i && an_abs(q) * A >> 15 > 60)
            an_line(x0, y0, x, y, an_abs(q) * A >> 17, 0);
        x0 = x;
        y0 = y;
    }
}
/* HEXA : six hexagones de tôle, un par oscillateur, qui tournent à leurs vrais rapports (ECART les accorde ou non) */
static void an_hexa(void)
{
    int32_t j, i, e = alg_lv(AN.a << 8);
    an_fade(208);
    an_up();
    for (j = 5; j >= 0; j--) {
        uint32_t r = 4096u + (uint32_t)(((ALG_HX[j] - 4096) * e) >> 11);
        int32_t R = 10 + j * 7 + (AN.hit * (6 - j) >> 8), x0 = 0, y0 = 0, v = an_l(clamp(130 + (5 - j) * 14 + AN.hit / 2, 0, 256));
        AN.m.o.p[j] += (AN.dt * r * (uint32_t)(3 + AN.e / 50) >> 11) * (j & 1 ? (uint32_t)-1 : 1u);
        for (i = 0; i <= 6; i++) {
            uint32_t th = AN.m.o.p[j] + (uint32_t)i * 10923u;
            int32_t x = AN_CX * 256 + (an_c(th) * R >> 7) * 5 / 2, y = AN_CY * 256 + (an_s(th) * R >> 7);
            if (i) {
                an_line(x0, y0, x, y, v, j == 5 || AN.hit > 120 ? 2 : 1);
                an_line(x0, y0, x, y, 30 + AN.hit / 3, 0);
            }
            x0 = x;
            y0 = y;
        }
    }
    an_disc(AN_CX * 256, AN_CY * 256, 4 * 256 + AN.hit * 10, an_l(256), 1, 0);
}
/* SPIRALE : une spirale qui s'ouvre sans fin. Quand un point sort, un autre naît au centre : l'image, comme le son, ne finit jamais.
 * VITESSE donne le sens : à droite elle s'ouvre, à gauche elle se referme, au milieu elle s'arrête */
static void an_spiral(void)
{
    int32_t k, i, f;
    AN.m.o.p[0] += (uint32_t)((int32_t)AN.dt * (AN.a - 64) / 3);
    AN.m.o.p[1] += AN.dt * 3u;
    f = (int32_t)(AN.m.o.p[0] >> 2 & 4095u);
    an_fade(222);
    an_up();
    for (k = 0; k < 4; k++) {
        int32_t x0 = 0, y0 = 0;
        for (i = 0; i < 17; i++) {
            int32_t z = i * 4096 + f, r = 187 * (alg_exp((17 * 4096 - z) / 4) >> 3) >> 4, x, y, v;           /* Q8 : 187 e^(-(17 - z) / 4) */
            uint32_t th = (uint32_t)k * 16384u + (uint32_t)(z * 5 / 4) + AN.m.o.p[1];
            v = an_s((uint32_t)(z / 17 * 8)) >> 7;
            x = AN_CX * 256 + ((an_c(th) >> 3) * (r >> 4) >> 8) * 7 / 4;
            y = AN_CY * 256 + ((an_s(th) >> 3) * (r >> 4) >> 8);
            v = an_l(clamp(v * 2, 0, 256));
            if (i)
                an_line(x0, y0, x, y, v / 3, 1);
            an_disc(x, y, 180 + r / 13, v, 0, 0);
            an_disc(x, y, 400 + r / 4, v / 4, 1, 1);
            x0 = x;
            y0 = y;
        }
    }
    an_disc(AN_CX * 256, AN_CY * 256, 8 * 256 + AN.hit * 8, 200, 1, 0);
}
/* SYNC : des lames de lumière. Chacune grandit, puis est coupée net quand le maître repart (l'éclair blanc). TENSION en serre plus */
static void an_blades(void)
{
    uint32_t r = alg_ratio((AN.a << 8) * 9 >> 9);
    int32_t x, y, rd = alg_lv(AN.b << 8), amp = 20 + (AN.e * 27 >> 8);
    uint32_t was = 0;
    r = r < 4096u ? 4096u : r;
    AN.m.o.p[0] += AN.dt * (uint32_t)(8 + AN.e / 30);
    an_fade(200);
    an_blur();
    an_up();
    for (x = 0; x < AN_W; x++) {
        uint32_t ph = ((uint32_t)x * 682u + AN.m.o.p[0]) & 0xFFFFu, p = (ph * (r >> 4) >> 8) & 0xFFFFu;
        int32_t q = alg_mix((int32_t)p, (an_s(p / 2u) * 2), rd), h = 3 + (q * amp >> 16), c = 0, st;
        st = 65536 / h;
        for (y = 0; y <= h; y++, c += st) {
            int32_t v = y >= h - 1 ? an_l(250) : an_l(28 + ((c >> 8) * (c >> 8) >> 8) * 130 / 256);
            an_put(x, AN_CY - y, v);
            if (y)
                an_put(x, AN_CY + y, v);
        }
        if (x && ph < was) {                            /* le maître repart */
            for (y = 0; y < AN_H; y++)
                an_put(x, y, 256 - an_abs(y - AN_CY) * 5);
            an_line(x * 256, 0, x * 256 + 1, AN_H * 256, 120 + AN.hit / 3, 0);
        }
        was = ph;
    }
}
/* POKEY : des envahisseurs. Leur corps est dessiné par la vraie suite de bits de la puce : SUITE et DIVISEUR en font d'autres créatures */
static void an_invaders(void)
{
    static const uint8_t body[8] = {0x4, 0x6, 0xF, 0xB, 0xF, 0x6, 0x4, 0x8}, keep[8] = {0xE, 0xF, 0xF, 0xB, 0xF, 0xF, 0xF, 0xB};
    uint32_t mode = (uint32_t)AN.a * 1536u >> 15, d = 1u + ((uint32_t)(AN.b >> 2) + (AN.st ? ((const alg_pokey_t *)AN.st)->add : 0u)) % 31u, st = AN.t / 260u;
    int32_t k, j, i, x, y, dx = (int32_t)(st % 12u);
    alg_pokey_t z;
    memset(&z, 0, sizeof z);
    z.seed = 77 + AN.note;
    dx = (dx < 6 ? dx : 12 - dx) * 3 - 9;
    an_fade(150);
    an_blur();
    an_up();
    for (k = 0; k < 40; k++)                            /* le ciel descend */
        an_put(k * 89 % 240, (int32_t)((uint32_t)(k * 37) + AN.t / (uint32_t)(30 + k % 3 * 20)) % AN_H, 60 + k % 4 * 30);
    for (k = 0; k < 6; k++) {
        int32_t hot = AN.hit > 20 && k == AN.note % 6, v = hot ? 256 : an_l(170 + (k & 1) * 40), oy = 28 + ((k + (int32_t)st) & 1) * 5 - (hot ? AN.hit >> 6 : 0);
        for (j = 0; j < 8; j++) {
            uint32_t row = 0;
            for (i = 0; i < 4; i++) {
                alg_pokey_clk(&z, mode, alg_pokey_n(d, 15), alg_pokey_n(d, 31), d);
                row |= (uint32_t)z.b << i;
            }
            row = (row & keep[j]) | body[j];
            if (j == 7)                                 /* les pattes */
                row = (st + (uint32_t)k) & 1u ? 0x9u : 0x6u;
            for (i = 0; i < 8; i++)                     /* le même dessin des deux côtés ; le bit 3 est au milieu */
                if (row >> (i < 4 ? i : 7 - i) & 1u)
                    for (y = 0; y < 5; y++)
                        for (x = 0; x < 4; x++)
                            an_put(8 + k * 39 + dx + i * 4 + x, oy + j * 5 + y, y == 4 ? v * 3 / 4 : v);
        }
        an_disc((24 + k * 39 + dx) * 256, (oy + 20) * 256, 26 * 256, hot ? 200 : 26, 1, 1);
    }
}

/* ================================================================ une image */
static uint16_t an_rgb(int32_t r, int32_t g, int32_t b) { return AN_SWAP((uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3)); }
/* la rampe de couleurs (charte, § 1) : fond, puis le violet principal, de plus en plus fort, rose, blanc.
 * hue 1 : la lueur tire vers le violet secondaire ; les traits restent au principal */
static void an_palette(uint32_t hue)
{
    static const uint8_t at[6] = {0, 50, 104, 150, 220, 255};
    static const uint8_t c[2][6][3] = {{{8, 0, 8}, {66, 0, 78}, {150, 0, 184}, {203, 0, 245}, {224, 64, 251}, {255, 255, 255}},
                                       {{8, 0, 8}, {58, 8, 92}, {150, 24, 232}, {203, 0, 245}, {224, 64, 251}, {255, 255, 255}}};
    int32_t i, k = 0;
    for (i = 0; i < 256; i++) {
        int32_t f, n;
        while (i > at[k + 1])
            k++;
        n = at[k + 1] - at[k];
        f = i - at[k];
#define AN_MIX(j) (c[hue][k][j] + (c[hue][k + 1][j] - c[hue][k][j]) * f / n)
        an_pal[i] = an_rgb(AN_MIX(0), AN_MIX(1), AN_MIX(2));
#undef AN_MIX
    }
}
/* l'ordre de TV_* : celui de la liste des algos (proto/maquette/liste.py) */
static const struct { void (*draw)(void); uint8_t hue; } AN_SCENES[] = {
    {an_acid, 0}, {an_fm, 0}, {an_mask, 0}, {an_noise, 1}, {an_logic, 0}, {an_walsh, 1}, {an_byte, 0}, {an_fbam, 0}, {an_feed, 0}, {an_modfm, 0},
    {an_dsf, 0}, {an_vps, 1}, {an_fold, 0}, {an_terrain, 1}, {an_addi, 0}, {an_vosim, 0}, {an_cross, 0}, {an_gendyn, 1}, {an_rungler, 0},
    {an_pulsar, 1}, {an_modes, 1}, {an_string, 0}, {an_skin, 0}, {an_grains, 1}, {an_divs, 0}, {an_butterfly, 0}, {an_cells, 0}, {an_howl, 0},
    {an_bird, 0}, {an_coil, 1}, {an_hexa, 0}, {an_spiral, 1}, {an_blades, 0}, {an_invaders, 0}};
/* l'heure et la voix : une fois par image. v : la voix la plus récente, 0 = silence */
static void an_tick(uint32_t view, uint32_t dt, const voice_t *v)
{
    AN.born = 0;
    if (AN.view != view + 1u || !AN.rng) {
        AN.view = (uint8_t)(view + 1u);
        AN.hue = 0xFF;
        AN.born = 1;
        AN.out = 0;                                     /* (c'était encore l'algo d'avant) */
        AN.t = 0;
        AN.rng = 0x2F6E2B1;
        memset(&AN.m, 0, sizeof AN.m);
        memset(an_g, 0, sizeof an_g);
    }
    AN.dt = dt > 100u ? 100u : dt;
    AN.t += AN.dt;
    AN.hit -= AN.hit * (int32_t)AN.dt / 160 + (AN.hit > 0);
    AN.hit = AN.hit < 0 ? 0 : AN.hit;
    if (v && v->age != AN.age) {                        /* une nouvelle note */
        AN.age = v->age;
        AN.hit = 256;
    }
    if (v)
        AN.note = v->note;
    AN.fe = v ? clamp(v->s[0] >> 12, 0, 4096) : 0;
    {
        int32_t to = v ? clamp(v->env_out >> 7, 0, 256) : 0;
        AN.pk = to > AN.pk ? to : an_ease(AN.pk, 48, 6000);
        to = clamp(to * 256 / (AN.pk < 48 ? 48 : AN.pk), 0, 256);
        AN.e = to > AN.e ? to : an_ease(AN.e, to, 120);
    }
    AN.l = 120 + (AN.e * 136 >> 8);
}
static void an_draw(uint16_t *px)                       /* AN_W x AN_H pixels, prêts pour l'écran */
{
    static const uint8_t dither[4] = {0, 4, 6, 2};      /* deux dégradés voisins se mélangent : pas de marches dans les sombres */
    uint32_t k = AN.view - 1u;
    int32_t x, y;
    if (k >= NELEM(AN_SCENES))
        return;
    if (AN.hue != AN_SCENES[k].hue)
        an_palette(AN.hue = AN_SCENES[k].hue);
    an_px = px;
    AN_SCENES[k].draw();
    for (y = 0; y < AN_H; y++)
        for (x = 0; x < AN_W; x++, px++) {
            int32_t v = *px + dither[(y & 1) * 2 + (x & 1)] - 3;
            *px = an_pal[v < 0 ? 0 : v > 255 ? 255 : v];
        }
}
