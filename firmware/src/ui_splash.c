/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* L'écran de démarrage « Faille » : neuf lignes plates se déchirent, puis TOXIC se recale par tranches, avec
 * « by Psychollapse » dessous. Il remplace celui de Felucca, dont le nom, la version et les crédits restent dans MENU > ABOUT.
 *
 * Temps      splash_frame(ms) ne dépend que de l'heure : une image en retard n'allonge pas l'animation. splash_run (main.c) dure SPL_MS au plus.
 * Dessin     une bande de 240 x 124 (tout le canevas, CV_MAX) recalculée puis envoyée : ~40 ms à 12 MHz, donc ~25 images par
 *            seconde. Rien d'autre ne bouge que la barre du bas (2 lignes).
 * Calcul     entiers 32 bits, aucun hasard conservé : spl_hash donne toujours la même image pour la même heure. Formes maison. */
#define SPL_MS 2000                                     /* durée totale */
#define SPL_Y0 44                                       /* haut de la bande sur l'écran */
#define SPL_H 124
#define SPL_CY 84                                       /* la ligne du milieu, dans la bande */
#define SPL_NAME_X 48                                   /* 5 lettres de 25 px, 5 px entre elles */
#define SPL_NAME_Y 60
#define SPL_BY_Y 98
#define SPL_BY_W 55                                     /* largeur en pixels de police */
/* couleurs de la charte (RGB565) : l'écran de démarrage ne suit pas la palette du menu */
#define SPL_BG 0x0801u
#define SPL_VIOLET 0xC81Eu
#define SPL_VIOLET2 0x895Cu
#define SPL_DARK 0x40ADu
#define SPL_WHITE 0xFFFFu
#define SPL_TEXT2 0xC618u

static const uint8_t SPL_NAME[5][5] = {{31, 4, 4, 4, 4}, {14, 17, 17, 17, 14}, {17, 10, 4, 10, 17}, {14, 4, 4, 4, 14}, {15, 16, 16, 16, 15}};   /* T O X I C */
/* « by Psychollapse » en Tiny5 (OFL), 6 lignes, bit 0 à gauche ; dessiné en x 2 */
static const uint32_t SPL_BY[6][2] = {{0x10003802u, 0x00000050u}, {0x365648A6u, 0x00263652u}, {0x515338AAu, 0x00735555u},
                                      {0x515408AAu, 0x00145555u}, {0x56230846u, 0x00633652u}, {0x00100020u, 0x00001000u}};

static int32_t spl_hash(uint32_t a, uint32_t b)         /* 0 .. 255 */
{
    uint32_t x = a * 374761393u + b * 668265263u;
    x = (x ^ (x >> 13)) * 1274126177u;
    return (int32_t)((x >> 16) & 255u);
}
/* 256 -> 0 pendant len ms à partir de t0 */
static int32_t spl_fade(int32_t ms, int32_t t0, int32_t len)
{
    return 256 - clamp((ms - t0) * 256 / len, 0, 256);
}

static void splash_frame(int32_t ms)
{
    static const uint16_t INK[3] = {SPL_DARK, SPL_VIOLET, SPL_VIOLET2};
    uint32_t f = (uint32_t)ms / 70u, l, r, b;           /* le hasard change 14 fois par seconde */
    int32_t e, open, x, q, bar;
    ms = clamp(ms, 0, SPL_MS);
    e = ms < 1500 ? sine_i((uint32_t)ms * 1431655u) : 0;       /* force de la déchirure : un demi-sinus de 1,5 s, Q15 */
    e = e < 0 ? 0 : e;
    open = ms > 1000 ? 256 : ms * 256 / 1000;           /* les lignes s'écartent */
    cv_begin(240, SPL_H, SPL_BG);
    for (l = 0; l < 9u; l++) {
        int32_t base = SPL_CY + (((int32_t)l - 4) * 8 * open) / 256, was = base;
        for (x = 0; x < 240; x += 2) {
            int32_t w = 256 - (x - 120) * (x - 120) / 57, y, top;    /* une bosse : 0 aux bords, 256 au centre */
            w = w < 0 ? 0 : w * w >> 8;
            y = base - (((12 + (spl_hash(l, (uint32_t)x) * 34 >> 8) * spl_hash(f, l) / 160) * w >> 8) * e >> 15);
            top = y < was ? y : was;
            cv_rect(x, top, 2, (y < was ? was : y) - top + 1, INK[l % 3u]);
            was = y;
        }
    }
    if (ms > 900) {
        q = spl_fade(ms, 900, 700);                     /* décalage des tranches du nom */
        cv_rect(SPL_NAME_X - 12, SPL_NAME_Y - 8, 169, ms > 1300 ? 64 : 41, SPL_BG);
        for (r = 0; r < 5u; r++) {
            int32_t dx = (spl_hash(r, f) - 128) * 70 / 256 * q / 256;
            uint16_t c = q > 12 && spl_hash(r + 9u, f) > 127 ? SPL_VIOLET : SPL_WHITE;
            for (l = 0; l < 5u; l++)
                for (b = 0; b < 5u; b++)
                    if ((SPL_NAME[l][r] >> (4u - b)) & 1u)
                        cv_rect(SPL_NAME_X + (int32_t)(l * 30u + b * 5u) + dx, SPL_NAME_Y + (int32_t)r * 5, 5, 5, c);
        }
    }
    if (ms > 1300) {
        q = spl_fade(ms, 1300, 300);
        for (r = 0; r < 6u; r++) {
            int32_t dx = (spl_hash(r + 20u, f) - 128) * 40 / 256 * q / 256;
            for (b = 0; b < SPL_BY_W; b++)
                if ((SPL_BY[r][b >> 5] >> (b & 31u)) & 1u)
                    cv_rect(120 - SPL_BY_W + (int32_t)b * 2 + dx, SPL_BY_Y + (int32_t)r * 2, 2, 2, SPL_TEXT2);
        }
    }
    cv_blit(0, SPL_Y0);
    bar = 120 * ms / SPL_MS;
    if (bar)
        lcd_fill(60, 222, (uint32_t)bar, 2, SPL_VIOLET);
    if (bar < 120)
        lcd_fill(60u + (uint32_t)bar, 222, 120u - (uint32_t)bar, 2, SPL_DARK);
}

static void splash_begin(void)                          /* juste après lcd_init : les lignes encore plates */
{
    lcd_fill(0, 0, 240, 240, SPL_BG);
    splash_frame(0);
    lcd_sync();
}

/* l'image finie, sans mouvement : après un plantage, avec MENU > ANIM OFF, dans l'émulateur et dans les tests */
static void draw_splash(void)
{
    lcd_fill(0, 0, 240, 240, SPL_BG);
    splash_frame(SPL_MS);
    lcd_sync();
}
