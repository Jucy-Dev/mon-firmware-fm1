/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* L'écran de démarrage « Faille » : une ligne s'ouvre en 31 traits qui remplissent tout l'écran et se déchirent, puis TOXIC se recale par tranches, avec
 * « by Psychollapse » dessous. Il remplace celui de Felucca, dont le nom, la version et les crédits restent dans MENU > ABOUT.
 *
 * Temps      splash_frame(ms) ne dépend que de l'heure : une image en retard n'allonge pas l'animation. splash_run (main.c) dure SPL_MS au plus.
 * Dessin     240 x 240, plus que le canevas (CV_MAX : 240 x 124) : trois bandes de 80 lignes, calculées pour la même heure et envoyées l'une
 *            après l'autre, ~77 ms à 12 MHz, donc ~13 images par seconde. cv_oy place chaque bande : tout est écrit en lignes de l'écran.
 * Couleurs   les violets de la charte en dégradé, du plus sombre au rose ; il glisse le long des lignes, même quand elles sont posées.
 * Calcul     entiers 32 bits, aucun hasard conservé : spl_hash donne toujours la même image pour la même heure. Formes maison. */
#define SPL_MS 3600                                     /* durée totale : 1,6 s de mouvement, puis 2 s pour lire les textes */
#define SPL_Y0 0                                        /* la zone animée sur l'écran */
#define SPL_H 240
#define SPL_BAND 80                                     /* une bande : le tiers de la zone */
#define SPL_CY 128                                      /* la ligne de départ, d'où sortent toutes les autres */
#define SPL_NL 31                                       /* les traits, tous les 8 px : 16 au-dessus de SPL_CY (y = 0), 14 au-dessous (y = 240 :
                                                         * juste sous l'écran, on ne voit que ses pointes) */
#define SPL_UP 16
#define SPL_NAME_X 48                                   /* 5 lettres de 25 px, 5 px entre elles */
#define SPL_NAME_Y 104
#define SPL_BY_Y 142
#define SPL_BY_W 55                                     /* largeur en pixels de police */
/* couleurs de la charte (RGB565) : l'écran de démarrage ne suit pas la palette du menu */
#define SPL_BG 0x0801u
#define SPL_VIOLET 0xC81Eu
#define SPL_VIOLET2 0x895Cu
#define SPL_DARK 0x600Eu
#define SPL_MID 0x7812u
#define SPL_ROSE 0xE21Fu
#define SPL_WHITE 0xFFFFu
#define SPL_TEXT2 0xC618u

static const uint8_t SPL_NAME[5][5] = {{31, 4, 4, 4, 4}, {14, 17, 17, 17, 14}, {17, 10, 4, 10, 17}, {14, 4, 4, 4, 14}, {15, 16, 16, 16, 15}};   /* T O X I C */
/* « by Psychollapse » en Tiny5 (OFL), 6 lignes, bit 0 à gauche ; dessiné en x 2 */
static const uint32_t SPL_BY[6][2] = {{0x10003802u, 0x00000050u}, {0x365648A6u, 0x00263652u}, {0x515338AAu, 0x00735555u},
                                      {0x515408AAu, 0x00145555u}, {0x56230846u, 0x00633652u}, {0x00100020u, 0x00001000u}};

/* le dégradé des lignes, une boucle : sombre, moyen, secondaire, puis le violet principal, qui domine, le rose, et retour */
#define SPL_NINK 12u
static const uint16_t SPL_INK[SPL_NINK] = {SPL_DARK, SPL_MID, SPL_VIOLET2, SPL_VIOLET, SPL_VIOLET, SPL_VIOLET,
                                           SPL_ROSE, SPL_VIOLET, SPL_VIOLET, SPL_VIOLET, SPL_VIOLET2, SPL_MID};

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

/* les traits, puis le nom et la signature par-dessus ; ce qui sort de la bande en cours est coupé par cv_rect */
static void splash_draw(int32_t ms)
{
    uint32_t f, l, r, b;
    int32_t e, open, x, q;
    f = (uint32_t)ms / 70u;                             /* le hasard change 14 fois par seconde */
    e = ms < 1500 ? sine_i((uint32_t)ms * 1431655u) : 0;       /* force de la déchirure : un demi-sinus de 1,5 s, Q15 */
    e = e < 0 ? 0 : e;
    open = ms > 1000 ? 256 : ms * 256 / 1000;           /* les lignes s'écartent */
    for (l = 0; l < SPL_NL; l++) {
        int32_t base = SPL_CY + (((int32_t)l - SPL_UP) * 8 * open) / 256, was = base;
        if (base < -cv_oy)                              /* les pointes ne vont que vers le haut : rien dans cette bande */
            continue;
        for (x = 0; x < 240; x += 2) {
            int32_t w = 256 - (x - 120) * (x - 120) / 57, y, top;    /* une bosse : 0 aux bords, 256 au centre */
            w = w < 0 ? 0 : w * w >> 8;
            y = base - (((12 + (spl_hash(l, (uint32_t)x) * 34 >> 8) * spl_hash(f, l) / 160) * w >> 8) * e >> 15);
            top = y < was ? y : was;
            cv_rect(x, top, 2, (y < was ? was : y) - top + 1,
                    SPL_INK[(l * 70u + 240u - (uint32_t)x + (uint32_t)ms / 12u) / 20u % SPL_NINK]);   /* 20 px par teinte, ~80 px/s */
            was = y;
        }
    }
    if (ms > 900) {
        q = spl_fade(ms, 900, 700);                     /* décalage des tranches du nom */
        cv_rect(SPL_NAME_X - 12, SPL_NAME_Y - 8, 169, ms > 1300 ? 64 : 41, SPL_BG);
        for (r = 0; r < 5u; r++) {
            int32_t dx = (spl_hash(r, f) - 128) * 70 / 256 * q / 256;
            uint16_t c = q > 12 && spl_hash(r + 9u, f) > 127 ? SPL_INK[2u + (r + f) % 5u] : SPL_WHITE;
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
    x = 120 * ms / SPL_MS;                              /* la barre, en dégradé du violet secondaire au rose, dans un mince cadre de fond */
    cv_rect(56, 218, 128, 10, SPL_BG);
    cv_rect(60, 222, 120, 2, SPL_DARK);
    for (b = 0; (int32_t)b * 24 < x; b++)
        cv_rect(60 + (int32_t)b * 24, 222, x - (int32_t)b * 24 < 24 ? x - (int32_t)b * 24 : 24, 2, SPL_INK[2u + b]);
}

static void splash_frame(int32_t ms)
{
    int32_t y;
    ms = clamp(ms, 0, SPL_MS);
    for (y = SPL_Y0; y < SPL_Y0 + SPL_H; y += SPL_BAND) {
        cv_begin(240, SPL_BAND, SPL_BG);
        cv_oy = -y;
        splash_draw(ms);
        cv_oy = 0;
        cv_blit(0, (uint32_t)y);
    }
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
