/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* ============================================================================================
 * BITMASK — timbre CLASSIQUE (onde MASK du moteur)
 * ============================================================================================
 * Idée       Un sinus coupé en 16 tranches, chacune gardée, inversée, coupée, répétée ou doublée. 32 masques, en
 *            deux banques : hachée et douce.
 * Calcul     Le masque avance avec l'enveloppe du filtre (SCAN), le LFO ou MOD MORPH ; deux masques voisins se
 *            fondent ; les bords sont adoucis par polyBLEP ; un filtre anti-DC retire la moyenne.
 * Auteur     Idée : Kodamo (synthétiseur MASK1). Algorithme et masques : maison, rien de repris.
 * Source 1   Kodamo MASK1 : écoute de la démonstration du constructeur, mode Slurred
 * Source 2   J. O. Smith, Introduction to Digital Filters, « DC blocker » :
 *            https://ccrma.stanford.edu/~jos/filters/
 * Source 3   V. Välimäki, polyBLEP : blep() de engines/src/dsp.c (Felucca-Engines, MIT)
 * Potard A   MASK, le masque de départ, 0 à 31
 * Potard B   SCAN, ampleur du balayage à l'attaque, 0 à 15 masques
 * Potard C   SOUFFLE, le bruit du MIX
 * Sur FM-1   191 à 235 instructions par échantillon et par voix, chaîne comprise ; beaucoup de divisions dans
 *            l'aigu : à mesurer en priorité sur la cible. */

/* ---- le détail
 * La période est coupée en 16 tranches (ph >> 28). Le masque dit,
 * tranche par tranche, ce qu'on joue :
 *   K garder la sinusoïde   F l'inverser (polarité)   M couper (silence)
 *   R répéter la tranche précédente (la sinusoïde décalée d'une tranche)
 *   D doubler : la tranche joue deux tranches de sinusoïde (en accéléré)
 * Deux banques de 16 masques ; un balayage reste dans la banque du masque de départ :
 *   0..15  « HACHÉE » : du sinus pur au plus haché. Plusieurs masques n'ont pas de fondamentale (1, 3, 6, 7, 9, 12 :
 *          ils sonnent une octave plus haut) : un balayage y fait sauter la hauteur perçue. Voulu pour les bruitages.
 *   16..31 « DOUCE » (2e tour, 2026-12-21, d'après la démo Kodamo : son sombre et doux, flûte / orgue) : chaque
 *          masque garde sa fondamentale (harmoniques sous la fondamentale, peu de DC) et ne diffère du précédent que
 *          d'UNE tranche ; la brillance monte régulièrement (centre de gravité des harmoniques 1,0 .. 3,5). Chaîne
 *          trouvée par recherche (une tranche changée à chaque pas), harmoniques vérifiées par DFT (script hors dépôt).
 * RATIO = masque de départ ; INDEX = ampleur du balayage (0 .. 15 masques au-dessus), qui suit l'enveloppe du filtre
 * (ENV, DECAY) : plus brillant à l'attaque, plus doux ensuite. SHAPE
 * (LFO, matrice) et MOD MORPH décalent aussi le masque. La position est fractionnaire (1/16 de masque) : entre deux
 * masques, on mélange les deux voisins (fondu), pour que le son se transforme sans marches (demande du 2026-12-21 :
 * « doux, flûte / orgue, qui évolue »). La position ne change qu'au début d'une période (pas de saut au milieu).
 * Repliement : chaque changement de tranche fait un saut ; il est adouci par polyBLEP (blep() de dsp.c, appliqué à la
 * phase de la tranche, saut J calculé à la frontière) tant qu'une tranche dure plus d'un échantillon (note
 * < ~2,7 kHz) ; au-delà, le repliement reste (sons très aigus : voulu, CLAUDE.md).
 * Anti-DC : un masque peut avoir une valeur moyenne (demi-sinus : 1/3 de la pleine échelle), qui ferait un « toc »
 * grave à chaque note (l'enveloppe de volume module ce DC) et mangerait la marge de la voix. On retire une moyenne
 * glissante d'un pôle (constante 512 échantillons, coupure ~14 Hz : J. O. Smith, Intro. to Digital Filters, « DC
 * blocker ») ; elle part de la valeur moyenne du masque de départ (SFX_MASK_DC), donc pas de toc au début. Coût : 1 à 2 lectures de sinus
 * par échantillon et par masque, 2 de plus près d'une frontière ; le double pendant un fondu. */
#define SFX_NMASK 32
static const char SFX_MASKS[SFX_NMASK][17] = {
    /* banque HACHÉE */
    "KKKKKKKKKKKKKKKK",  /*  0 sinus pur */
    "KKKKKKKKFFFFFFFF",  /*  1 sinus redressé : une octave plus haut */
    "KKKKKKKKMMMMMMMM",  /*  2 demi-sinus */
    "KKKKMMMMFFFFMMMM",  /*  3 bosses espacées */
    "KKKKFFFFKKKKFFFF",  /*  4 */
    "KKRRKKRRFFRRFFRR",  /*  5 marches */
    "KMKMKMKMFMFMFMFM",  /*  6 haché fin */
    "KFKFKFKFFKFKFKFK",  /*  7 replié */
    "DDDDMMMMDDDDMMMM",  /*  8 doublé */
    "KMMMKMMMFMMMFMMM",  /*  9 impulsions */
    "KRFMKDRFMKFRDMKF",  /* 10 irrégulier */
    "KFMRKFMRDMFKRMDF",  /* 11 */
    "KMMMMMMMFMMMMMMM",  /* 12 deux pointes */
    "FDKMRKFDMRFKDRMK",  /* 13 chaos */
    "DMMMMMMMMMMMMMMD",  /* 14 fil */
    "KMDMFMRMKMDMFMRM",  /* 15 éclats */
    /* banque DOUCE : une tranche change à chaque pas */
    "KKKKKKKKKKKKKKKK",  /* 16 sinus pur */
    "KKKKKKKKKKKKKKMK",  /* 17 */
    "KMKKKKKKKKKKKKMK",  /* 18 h2, h3 à -17 dB */
    "KMKKKKKKKKKKKMMK",  /* 19 */
    "KMKKKKKKFKKKKMMK",  /* 20 */
    "KMKKKKKFFKKKKMMK",  /* 21 */
    "KMMKKKKFFKKKKMMK",  /* 22 */
    "KMMKKKKFFMKKKMMK",  /* 23 */
    "KMMKKKMFFMKKKMMK",  /* 24 */
    "KMMKKKMFFMKKKMMR",  /* 25 */
    "DMMKKKMFFMKKKMMR",  /* 26 */
    "DMMKKKMFFMMKKMMR",  /* 27 */
    "DMMKDKMFFMMKKMMR",  /* 28 */
    "DMMKDKMFFDMKKMMR",  /* 29 */
    "DFMKDKMFFDMKKMMR",  /* 30 */
    "DFMRDKMFFDMKKMMR",  /* 31 le plus brillant de la banque */
};
/* la valeur moyenne de chaque masque (Q15, calculée par DFT) : point de départ du filtre anti-DC */
static const int16_t SFX_MASK_DC[SFX_NMASK] = {
    0, 20860, 10430, 10422, 0, 10427, 10428, -3, 0, 4783, 96, -1036, 791, 325, 758, 0,
    0, 1132, 3, 1695, 2486, 1689, -2, 1127, -4, -738, -372, 1319, 1168, -241, -1370, -1675,
};

/* valeur de la tranche k (opération op) à la phase ph ; start / end : valeurs exactes aux bords de la tranche */
static inline int32_t sfx_mask_at(char op, uint32_t ph)
{
    switch (op) {
    case 'F': return -sine_i(ph);
    case 'M': return 0;
    case 'R': return sine_i(ph - 0x10000000u);
    case 'D': return sine_i((ph & 0xF0000000u) + ((ph & 0x0FFFFFFFu) << 1));
    default: return sine_i(ph);
    }
}
static inline int32_t sfx_mask_start(char op, uint32_t k) { return sfx_mask_at(op, k << 28); }
static inline int32_t sfx_mask_end(char op, uint32_t k)
{
    uint32_t b = (k + 1u) << 28;                        /* le bord de droite, vu de l'intérieur de la tranche */
    switch (op) {
    case 'F': return -sine_i(b);
    case 'M': return 0;
    case 'R': return sine_i(b - 0x10000000u);
    case 'D': return sine_i(b + 0x10000000u);
    default: return sine_i(b);
    }
}

/* la position visée pour ce bloc, en 1/16 de masque : RATIO + INDEX x enveloppe (ENV) + SHAPE (+ MORPH), bornée à
 * la banque du masque de départ (0..240 ou 256..496) */
static int32_t sfx_mask_target(const sfx_patch_t *pa, const vmod_t *m, int32_t env, int32_t fe12)
{
    int32_t span = pa->index * 15 * 16 / 127;                       /* 1/16 de masque */
    int32_t e = env * fe12 / 127;                                   /* 0..4096 */
    int32_t lo = pa->ratio & 16 ? 16 * 16 : 0;                      /* début de la banque */
    int32_t mk = (int32_t)pa->ratio * 16 + ((span * e) >> 12) + ((m->shape - (64 << 8)) >> 6);
    return clamp(mk, lo, lo + 15 * 16);
}

/* un échantillon du masque mk à la phase ph, sauts adoucis (polyBLEP sur la phase de la tranche) */
static inline int32_t sfx_mask_sample(const char *mk, uint32_t ph, uint32_t linc)
{
    uint32_t k = ph >> 28, lp = ph << 4;
    int32_t y = sfx_mask_at(mk[k], ph);
    if (linc) {
        int32_t r = blep(lp, linc), j;
        if (r) {
            if (lp < linc)                              /* juste après le bord gauche de la tranche k */
                j = sfx_mask_start(mk[k], k) - sfx_mask_end(mk[(k - 1u) & 15u], (k - 1u) & 15u);
            else                                        /* juste avant le bord droit */
                j = sfx_mask_start(mk[(k + 1u) & 15u], (k + 1u) & 15u) - sfx_mask_end(mk[k], k);
            y += ((j >> 1) * r) >> 15;                  /* |j / 2| <= 32767, |r| <= 32768 : < 2^31 */
        }
    }
    return y;
}

static void sfx_mask_run(const sfx_patch_t *pa, voice_t *v, sfx_vx_t *x, int32_t *b, uint32_t n, uint32_t inc,
                         const vmod_t *m, int32_t env, int32_t fe12)
{
    uint32_t ph = v->ph[0], linc = inc < 0x10000000u ? inc << 4 : 0, i;
    int32_t want = sfx_mask_target(pa, m, env, fe12), pos, fr, dc;
    const char *ma, *mb;
    if (x->kprev < 0) {                                 /* 1er bloc de la note */
        x->kprev = want;
        x->mdc = SFX_MASK_DC[want >> 4] * 256;
    }
    pos = x->kprev;
    dc = x->mdc;
    ma = SFX_MASKS[pos >> 4];
    mb = SFX_MASKS[(pos >> 4) + ((pos & 15) != 0)];    /* le voisin du dessus (fr = 0 : inutilisé) */
    fr = pos & 15;                                      /* part du masque suivant, 0..15 / 16 */
    for (i = 0; i < n; i++) {
        int32_t y = sfx_mask_sample(ma, ph, linc);
        if (fr)
            y += ((sfx_mask_sample(mb, ph, linc) - y) * fr) >> 4;
        dc += (y * 256 - dc) >> 9;                      /* |y| <= ~49000 : y x 256 < 2^24 */
        b[i] = clamp(y - (dc >> 8), -32768, 32767);
        if (ph + inc < ph && pos != want) {             /* une période finie : la position peut changer */
            pos = x->kprev = want;
            ma = SFX_MASKS[pos >> 4];
            mb = SFX_MASKS[(pos >> 4) + ((pos & 15) != 0)];
            fr = pos & 15;
        }
        ph += inc;
    }
    v->ph[0] = ph;
    x->mdc = dc;
}
