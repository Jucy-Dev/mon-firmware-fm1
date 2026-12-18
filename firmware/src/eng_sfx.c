/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* SFX : moteur de bruitages pour le live (tekno / mental), un « macro-oscillateur » à plusieurs modes.
 * Le paramètre MODE (EDIT 1, P_E0) choisit l'algorithme ; les 7 autres paramètres changent de sens selon
 * le mode (hook desc, comme le MODE du moteur NOISE). Destiné à l'emplacement n°14 (CLAUDE.md, « Objectif
 * final ») ; pas encore branché dans le firmware : prototype WAV dans proto/sfx_wav.c.
 *
 * Contrainte du hook desc (felucca_engine.h) : pour un même slot, tous les modes ont la même plage et le même
 * défaut. Ici tous les slots E1..E7 vont de 0 à 127.
 *
 *   slot   METAL (FM 2 op.)   SCRCH (cri)                              ACID (ligne acid, aiguë, stridente)
 *   E1     RATIO              FILT   sommet du filtre (suit la note)     CUT    fréquence du filtre au repos
 *   E2     INDEX              SWEEP  amplitude du « wAaa »                RESO   résonance (le « squelch »)
 *   E3     DECAY              DECAY  refermeture du filtre                ENV    ouverture du filtre à chaque note
 *   E4     SUST               RESO   résonance (sifflement)               DECAY  vitesse de refermeture
 *   E5     FDBK               DRIVE  saturation                           ACCNT  effet de la vélocité (accents)
 *   E6     FINE (64 = 0)      ROUGH  rugosité à ~70 Hz (« qui vibre »)    DRIVE  saturation
 *   E7     VEL                SCOOP  la note part plus bas et remonte     WAVE   0..63 scie, 64..127 carrée
 *
 *   Modes 3 à 12 (WOW, RATCH, GROWL, VOWEL, RING, CRUSH, SING, PING, WAH, COMB) : des variantes d'ACID, mêmes
 *   potards que ACID (CUT RESO ENV DECAY ACCNT DRIVE WAVE) ; chacune ajoute une idée au rendu ACID (section
 *   « variantes d'ACID » plus bas). Mises au point à l'écoute sur ACID HI (session du 2026-12-15).
 *
 * Calcul (règles du FM-1, voir CLAUDE.md et bsp/docs/CPU.md) : entiers uniquement, phases en uint32_t,
 * AUCUNE multiplication 64 bits ; ce qui peut l'être est calculé une fois par bloc de CTL = 32 échantillons. */

enum {
    SFX_METAL, SFX_SCREECH, SFX_ACID,
    SFX_WOW, SFX_RATCHET, SFX_GROWL, SFX_VOWEL, SFX_RING, SFX_CRUSH,   /* variantes d'ACID */
    SFX_SING, SFX_PING, SFX_WAH, SFX_COMB,                             /* variantes d'ACID avec le filtre doux */
    SFX_NMODES
};
static const char *const N_SFX_MODE[] = {"METAL", "SCRCH", "ACID", "WOW", "RATCH", "GROWL", "VOWEL",
                                         "RING", "CRUSH", "SING", "PING", "WAH", "COMB"};

/* ================================================================ METAL --- */
/* FM à 2 opérateurs (ancien prototype eng_fm2.c, porteuse fixée à 1 x la note).
 *
 * Source : J. M. Chowning, « The Synthesis of Complex Audio Spectra by Means of Frequency Modulation »,
 * JAES 21 (1973) ; formulation en modulation de phase de J. O. Smith III, Spectral Audio Signal Processing,
 * « FM Synthesis » (https://ccrma.stanford.edu/~jos/sasp/) :
 *     mod(t) = sin(2 pi fm t + fb * mod(t - 1))
 *     out(t) = sin(2 pi fc t + I(t) * mod(t))
 *   fc = la note, fm = note x RATIO (+ FINE) ; I(t) part de INDEX et descend vers INDEX x SUST en DECAY.
 *   K = I / (2 pi) x 2^17 = I x 20861 pour un mod en Q15. INDEX 0..127 -> K = INDEX^2 x 10 (I max ~7,7 rad) ;
 *   FDBK 0..127 -> Kfb = FDBK^2 x 2 (~1,5 rad max).
 * État : ph[0] porteuse, ph[1] modulateur, s[0] enveloppe de l'indice (Q24), s[1] s[4] deux dernières sorties
 * du modulateur (moyenne pour le feedback, comme la DX7), s[5] K du bloc précédent (rampe sur le bloc). */

/* RATIO : 16 rapports (Q12, 4096 = 1), chacun sur 8 valeurs du potard 0..127 (plage commune des modes) */
#define SFX_R8(x) x, x, x, x, x, x, x, x
static const char *const N_SFX_RATIO[128] = {
    SFX_R8("0.5"), SFX_R8("1"), SFX_R8("1.5"), SFX_R8("2"), SFX_R8("2.5"), SFX_R8("3"), SFX_R8("3.5"), SFX_R8("4"),
    SFX_R8("5"), SFX_R8("6"), SFX_R8("7"), SFX_R8("8"), SFX_R8("9"), SFX_R8("11"), SFX_R8("13"), SFX_R8("1.41")};
static const uint16_t SFX_RATIO_Q12[] = {2048, 4096, 6144, 8192, 10240, 12288, 14336, 16384,
                                         20480, 24576, 28672, 32768, 36864, 45056, 53248, 5793};   /* 1.41 = racine de 2 */

/* inc x r / 4096 en 32 bits (r < 2^16), sans produit 64 bits */
static inline uint32_t sfx_scale_inc(uint32_t inc, uint32_t r)
{
    return (inc >> 12) * r + (((inc & 4095u) * r) >> 12);
}

static void sfx_metal_note_on(voice_t *v)
{
    v->s[0] = 1 << 24;                                  /* l'indice repart de INDEX : attaque brillante */
    v->s[1] = v->s[4] = v->s[5] = 0;
}

static void sfx_metal_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    uint32_t cinc = m->inc, minc, cph = v->ph[0], mph = v->ph[1], i;
    int32_t env = v->s[0], m1 = v->s[1], m2 = v->s[4], k0 = v->s[5];
    int32_t idx, k1, kfb, vf, fine;

    minc = sfx_scale_inc(m->inc, SFX_RATIO_Q12[clamp(p[P_E1], 0, 127) >> 3]);
    fine = clamp(p[P_E6], 0, 127) - 64;                 /* +-64 / 4096 = +-1,6 % : battements */
    minc += (uint32_t)((int32_t)(minc >> 12) * fine);

    if (p[P_E3] < 127) {                                /* DECAY 127 = pas de descente */
        int32_t target = clamp(p[P_E4], 0, 127) * 132104;   /* SUST -> Q24 */
        int32_t T = 2 + (p[P_E3] * p[P_E3]) / 4;            /* ~1,5 ms .. ~2,9 s */
        env += (target - env) / T;
    }
    idx = clamp(p[P_E2] + ((m->shape - (64 << 8)) >> 8), 0, 127);
    k1 = idx * idx * 10;                                /* <= 161290 */
    k1 = (k1 * (env >> 12)) >> 12;
    vf = 127 * 127 - clamp(p[P_E7], 0, 127) * (127 - (int32_t)v->vel);
    k1 = (k1 * (vf >> 2)) >> 12;
    kfb = clamp(p[P_E5], 0, 127) * clamp(p[P_E5], 0, 127) * 2;

    for (i = 0; i < n; i++) {
        int32_t k = k0 + (((k1 - k0) * (int32_t)i) >> CTL_LOG2);
        int32_t mod = sine_i(mph + (uint32_t)mul_wrap((m1 + m2) >> 1, kfb));
        int32_t car = sine_i(cph + (uint32_t)mul_wrap(mod, k));
        m2 = m1;
        m1 = mod;
        mph += minc;
        cph += cinc;
        out[i] += voice_amp(car, m, i);
    }
    v->ph[0] = cph;
    v->ph[1] = mph;
    v->s[0] = env;
    v->s[1] = m1;
    v->s[4] = m2;
    v->s[5] = k1;
}

/* ============================================================== SCREECH --- */
/* Un son court qui « crie ». Chaîne (dans cet ordre) :
 *
 *   dent de scie -> filtre SVF résonant -> saturation -> tremblement d'amplitude -> (enveloppe de la partie)
 *     ^ hauteur : note - SCOOP (remonte en ~25 ms) + vibrato rugueux
 *                         ^ fréquence : FILT (suit la note) - SWEEP x (1 - enveloppe AD rapide) (+ SHAPE de l'hôte)
 *
 * Pourquoi ça crie :
 *   - la résonance place une crête étroite dans la zone 2-4 kHz, là où l'oreille est la plus sensible
 *     (courbes d'égale sonie, ISO 226) : c'est le côté « strident » ;
 *   - l'enveloppe du filtre ouvre puis referme la crête (« wAAa ») : comme une bouche qui s'ouvre ;
 *   - la rugosité : un cri humain se distingue d'une voix par une modulation rapide d'amplitude, entre
 *     30 et 150 Hz (L. H. Arnal et al., « Human screams occupy a privileged niche in the communication
 *     soundscape », Current Biology 25, 2015). Cette référence n'est PAS dans la liste de CLAUDE.md : c'est un
 *     choix perceptif, pas une formule DSP. On l'imite par un LFO à ~70 Hz, un peu aléatoire.
 *
 * Briques et sources :
 *   - dent de scie polyBLEP : osc_saw() de engines/src/dsp.c (V. Välimäki, polyBLEP) ;
 *   - filtre : SVF trapézoïdal d'A. Simper, coefficients de tsvf_coef() (dsp.c) ; on prend la sortie
 *     passe-bande (v1) plus un quart de passe-bas (v2) : surtout la crête, un peu de corps ;
 *     cf. J. O. Smith, Introduction to Digital Filters, « resonators » (https://ccrma.stanford.edu/~jos/filters/) ;
 *   - saturation : softclip() de dsp.c (tanh tabulée).
 * Repliement : la dent de scie est limitée en bande (polyBLEP) ; la saturation, elle, replie au-dessus de
 *   22 kHz (pas de suréchantillonnage, trop cher ici). Pour ce bruitage agressif, c'est accepté.
 *
 * Niveaux (Q15) : scie +-32768 -> /2 à l'entrée du filtre (les états du SVF restent sous +-150000 même à la
 *   résonance maximale, Q ~ 7) -> y <= ~190000 -> x DRIVE (1 .. 17, Q4) <= 5e7 -> softclip <= 32767
 *   -> x tremblement (Q15, <= 1) -> voice_amp : crête <= VOICE_FS. La sortie est bornée quel que soit le réglage.
 *
 * Coût par échantillon : une scie (polyBLEP), un SVF (6 multiplications), une tanh tabulée, un sinus tabulé,
 *   2 multiplications. Par bloc : une division (coefficients du SVF) et une (décroissance), comme FM2.
 *
 * État : ph[0] phase de la scie, ph[1] phase du LFO de rugosité ; s[0] enveloppe du filtre (Q24),
 *   s[1] s[2] états du SVF, s[3] graine du bruit, s[4] enveloppe du scoop (Q24), s[6] 1 = enveloppe en attaque. */

/* LFO de rugosité : ~70 Hz, incrément de phase = 70 / FS x 2^32 (constante calculée à la compilation) */
#define SFX_ROUGH_INC ((uint32_t)((70ull << 32) / FS))

static void sfx_screech_note_on(voice_t *v)
{
    v->s[0] = 0;                                        /* le filtre part fermé et s'ouvre en ~6 ms */
    v->s[6] = 1;
    v->s[4] = 1 << 24;                                  /* le scoop part de son maximum */
    v->s[3] = (int32_t)(v->age * 2654435761u) | 1;      /* graine du bruit (jamais 0 : xorshift) */
    if (!v->env && !v->env_out)                         /* voix neuve : filtre vide */
        v->s[1] = v->s[2] = 0;
}

static void sfx_screech_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t filt = clamp(p[P_E1], 0, 127), sweep = clamp(p[P_E2], 0, 127), decay = clamp(p[P_E3], 0, 127);
    int32_t reso = clamp(p[P_E4], 0, 127), drive = clamp(p[P_E5], 0, 127), rough = clamp(p[P_E6], 0, 127);
    int32_t scoop = clamp(p[P_E7], 0, 127);
    int32_t fenv = v->s[0], penv = v->s[4], ic1 = v->s[1], ic2 = v->s[2];
    uint32_t ph = v->ph[0], rph = v->ph[1], inc, rinc, i;
    int32_t p16, cut, gq4, depth, jit;
    tsvf_t c;

    /* --- une fois par bloc --- */
    /* enveloppe du filtre : attaque linéaire en 8 blocs (~6 ms : franche mais sans clic),
     * puis décroissance exponentielle, constante T = 2 + DECAY^2 / 16 blocs (~1,5 ms .. ~0,75 s) */
    if (v->s[6]) {
        fenv += (1 << 24) / 8;
        if (fenv >= 1 << 24) {
            fenv = 1 << 24;
            v->s[6] = 0;
        }
    } else {
        fenv -= fenv / (2 + decay * decay / 16);
    }
    penv -= penv >> 5;                                  /* scoop : constante 32 blocs ~ 23 ms */

    /* hauteur (1/16 de demi-ton) : note - SCOOP (jusqu'à une octave) x penv, + vibrato rugueux
     * (courbe en ROUGH^2 : +-0,75 demi-ton à 64, +-3 demi-tons à 127, suivant le LFO) + un peu de hasard par bloc */
    jit = (int32_t)(noise32(&v->s[3]) >> 28) - 8;       /* -8..7 */
    p16 = m->pitch16 - ((scoop * 192 / 127) * (penv >> 12) >> 12)
        + ((rough * rough * 3 * (sine_i(rph) >> 3)) >> 22) + ((jit * rough) >> 7);
    inc = cents_inc(clamp(p16, 0, 2047), 0, m->fine);

    /* fréquence du filtre (unités du paramètre cutoff, 0..127 << 8 ; 1 unité ~ 0,86 demi-ton) :
     * FILT = sommet du cri au do 4 (note 60 ; FILT 93 ~ 3 kHz), suit la note à 50 % seulement
     * (1/16 de demi-ton = 9,3 / 256 d'unité) : à 100 %, les notes aiguës envoyaient la crête vers 14 kHz. L'enveloppe monte JUSQU'À FILT puis redescend :
     * fermé de SWEEP x (1 - enveloppe), jusqu'à ~36 unités (~2,6 octaves) sous FILT, un peu plus aux
     * vélocités hautes. (Une enveloppe qui pousse AU-DESSUS de FILT envoie la crête vers 10-15 kHz, où la
     * scie n'a presque plus d'énergie : le son perd son cri, mesuré sur les WAV.)
     * + modulation SHAPE de l'hôte (LFO, matrice ; 64 << 8 = neutre) */
    cut = (filt << 8) + (((m->pitch16 - 60 * 16) * 149) >> 4);
    cut -= ((sweep * 72 * (64 + (int32_t)v->vel / 2) >> 7) * (4096 - (fenv >> 12))) >> 12;
    cut += m->shape - (64 << 8);
    tsvf_coef(&c, cut, reso);                           /* borne la fréquence à 0..127 << 8 */

    gq4 = 16 + drive * 2;                               /* DRIVE : x1 .. x16,9 (Q4) */
    /* profondeur du tremblement (Q15) : presque linéaire en bas, plus forte en haut de course :
     * 0,40 à ROUGH 64, 0,61 à 90, 0,97 à 127 (au-delà de 1 l'amplitude changerait de signe) */
    depth = rough * 160 + rough * rough * 7 / 10;
    /* rythme du LFO : 70 Hz +- jusqu'à 25 % tiré au hasard à chaque bloc (ROUGH 127) : une vibration
     * moins mécanique, plus proche d'une gorge que d'un trémolo de pédale */
    rinc = SFX_ROUGH_INC + (uint32_t)(jit * rough * (int32_t)(SFX_ROUGH_INC >> 12));

    /* --- par échantillon --- */
    for (i = 0; i < n; i++) {
        int32_t x = osc_saw(ph, inc) >> 1, v3, v1, v2, y, am;
        /* SVF de Simper (même calcul que tsvf_lp de dsp.c, en gardant aussi la sortie passe-bande v1) */
        v3 = x - ic2;
        v1 = (c.a1 * ic1 + c.a2 * v3) >> 13;
        v2 = ic2 + ((c.a2 * ic1 + c.a3 * v3) >> 13);
        ic1 = clamp(2 * v1 - ic1, -150000, 150000);
        ic2 = clamp(2 * v2 - ic2, -150000, 150000);
        y = v1 + (v2 >> 2);
        y = softclip((y * gq4) >> 4);
        am = 32767 - ((depth * ((sine_i(rph) + 32767) >> 1)) >> 15);   /* 1 - depth x (0..1) */
        y = (y * am) >> 15;
        ph += inc;
        rph += rinc;
        out[i] += voice_amp(y, m, i);
    }
    v->ph[0] = ph;
    v->ph[1] = rph;
    v->s[0] = fenv;
    v->s[1] = ic1;
    v->s[2] = ic2;
    v->s[4] = penv;
}

/* ================================================================= ACID --- */
/* Une ligne « acid » (le son de basse des années 90 que l'acid tekno pousse dans la distorsion), jouée aiguë :
 * à chaque note, une enveloppe ouvre d'un coup un filtre passe-bas très résonant, qui se referme vite :
 * le « piou / squelch ». Les notes à forte vélocité (accents) ouvrent plus et sonnent plus fort.
 *
 *   scie ou carrée -> passe-bas 4 pôles résonant -> saturation -> (enveloppe de la partie)
 *                       ^ fréquence : CUT (suit la note à 50 %) + ENV x enveloppe (x accent) + SHAPE de l'hôte
 *
 * Filtre 4 pôles (24 dB / octave, la pente des filtres « acid ») : deux SVF de Simper (dsp.c) en série,
 *   le 1er avec la résonance RESO, le 2e sans résonance (amortissement 1,41 : Butterworth, gain <= 1) ; une
 *   approximation simple et toujours stable d'un filtre en échelle à 4 pôles (J. O. Smith, Introduction to
 *   Digital Filters, filtres en cascade ; l'échelle elle-même n'est pas modélisée).
 * Enveloppe du filtre : saute à 1 à chaque note, puis décroît (exponentielle, T = 2 + DECAY^2 / 16 blocs :
 *   ~1,5 ms .. ~0,75 s). ENV 127 = +48 unités au sommet (~3,5 octaves). ACCNT : part de ENV donnée par
 *   la vélocité (0 = aucune, 127 = toute : une note douce n'ouvre presque pas).
 * Saturation : softclip() (tanh tabulée), gain 1..17 (DRIVE), comme SCRCH.
 * Repliement : oscillateurs polyBLEP, passe-bas 24 dB / oct ; la saturation replie un peu au-dessus de 22 kHz
 *   (accepté : son agressif).
 *
 * Résonance : plus forte que celle de SCRCH, presque jusqu'à l'auto-oscillation (sinon la fondamentale de la
 *   note domine et la saturation écrase la crête : mesuré sur les WAV, plus de « squelch ») : amortissement
 *   k = 2 - RESO x 1,95 / 127 (Q12), soit Q ~ 0,5 .. ~21.
 * Niveaux : onde +-32768 -> /8 (+-4096 : à Q 21 la crête reste sous ~86000) -> 1er SVF (états bornés +-150000)
 *   -> /2 -> 2e SVF (gain <= 1 ; entrée <= 43000 : les produits a1 x ic1 + a2 x v3 tiennent en 32 bits)
 *   -> x DRIVE / 2 (Q4 : 43000 x 270 < 2^31) -> softclip <= 32767 -> voice_amp : crête <= VOICE_FS.
 * Coût par échantillon : une onde polyBLEP (deux pour la carrée), deux SVF (12 multiplications), une tanh
 *   tabulée. Par bloc : deux divisions (coefficients des deux SVF) et une (décroissance).
 *
 * État : ph[0] phase de l'onde ; s[0] enveloppe du filtre (Q24), s[1] s[2] 1er SVF, s[4] s[5] 2e SVF. */

static void sfx_acid_note_on(voice_t *v)
{
    v->s[0] = 1 << 24;                                  /* le filtre s'ouvre d'un coup : attaque franche */
    if (!v->env && !v->env_out)
        v->s[1] = v->s[2] = v->s[4] = v->s[5] = 0;
}

static void sfx_acid_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    int32_t cutp = clamp(p[P_E1], 0, 127), reso = clamp(p[P_E2], 0, 127), envamt = clamp(p[P_E3], 0, 127);
    int32_t decay = clamp(p[P_E4], 0, 127), accent = clamp(p[P_E5], 0, 127), drive = clamp(p[P_E6], 0, 127);
    int square = clamp(p[P_E7], 0, 127) >= 64;
    int32_t fenv = v->s[0], a1 = v->s[1], a2 = v->s[2], b1 = v->s[4], b2 = v->s[5];
    uint32_t ph = v->ph[0], inc = m->inc, i;
    int32_t cut, amt, gq4;
    tsvf_t c1, c2;

    /* --- une fois par bloc --- */
    fenv -= fenv / (2 + decay * decay / 16);
    /* accent : la part ACCNT de ENV suit la vélocité, le reste est toujours là (Q7) */
    amt = (envamt * (128 * 127 - accent * (127 - (int32_t)v->vel))) / (127 * 128);   /* 0..127 */
    cut = (cutp << 8) + (((m->pitch16 - 60 * 16) * 149) >> 4);   /* suit la note à 50 % (comme SCRCH) */
    cut += ((amt * 96) * (fenv >> 12)) >> 12;           /* + jusqu'à 48 unités (127 x 96 / 256) */
    cut += m->shape - (64 << 8);
    tsvf_coef_k(&c1, cut, 8192 - reso * 8000 / 127);   /* k : 2,0 .. 0,047 (Q12) */
    tsvf_coef_k(&c2, cut, 5793);                        /* amortissement 1,41 (Q12) : sans résonance */
    gq4 = 16 + drive * 2;

    /* --- par échantillon --- */
    for (i = 0; i < n; i++) {
        int32_t x = (square ? osc_pulse(ph, inc, 0x80000000u) : osc_saw(ph, inc)) >> 3;
        int32_t y = tsvf_lp(&c1, x, &a1, &a2);
        y = tsvf_lp(&c2, y >> 1, &b1, &b2);
        y = softclip((y * gq4) >> 1);                   /* >> 1 et non >> 4 : rattrape le / 8 et le / 2 d'avant */
        ph += inc;
        out[i] += voice_amp(y, m, i);
    }
    v->ph[0] = ph;
    v->s[0] = fenv;
    v->s[1] = a1;
    v->s[2] = a2;
    v->s[4] = b1;
    v->s[5] = b2;
}

/* ================================================== variantes d'ACID --- */
/* Dix modes qui partent du rendu ACID (même chaîne, mêmes potards) et y ajoutent chacun une idée.
 *
 *   WOW    accent qui s'accumule (le circuit d'accent du TB-303 : un condensateur se charge sur les accents
 *          rapprochés ; décrit dans les analyses du circuit et sur les forums x0xb0x / Devil Fish). Une bosse
 *          lissée (~6 ms) ouvre le filtre sur les accents, d'autant plus que la « charge » de la partie est pleine
 *          (+50 % par accent, -25 % par note).
 *   RATCH  l'enveloppe du filtre repart 3 fois par note (toutes les 49 blocs, ~36 ms), à 75 % puis 56 %.
 *   GROWL  « Filter FM » du Devil Fish : l'onde module la fréquence du 1er filtre à la vitesse audio (+-10 à 20
 *          unités, ~0,7 à 1,4 octave). Approximation (pas dans les références) : coefficients du SVF interpolés
 *          linéairement entre deux jeux calculés par bloc, au lieu d'une division par échantillon.
 *   VOWEL  un 3e filtre résonant en parallèle (passe-bande, Q ~10), +14 unités (~1 octave), qui bouge deux fois
 *          moins : deux crêtes, comme une voyelle (filtres en parallèle : J. O. Smith, Introduction to Digital
 *          Filters).
 *   RING   après la saturation, moitié sec, moitié multiplié par une sinusoïde à 1,5 x la note.
 *   CRUSH  le filtre ne bouge que par 8 marches et n'est relu que tous les 3 blocs (~2,2 ms) : squelch en escalier.
 * Avec le FILTRE DOUX (après la saturation, passe-bas 2 pôles Butterworth à ~8 kHz, index 113 : enlève le
 * grésillement de la saturation ; le squelch est sous 6 kHz) :
 *   SING   le filtre résonant est ACCORDÉ sur le 3e harmonique de la note ; le 2e filtre (sans résonance) fait le
 *          « piou » avec l'enveloppe. Saturation / 2.
 *   PING   ACID à 50 % + un résonateur (SVF, Q ~400) accordé 2 octaves au-dessus de la note, frappé par une
 *          impulsion à chaque note : un « ting » pur (le filtre résonant comme résonateur : J. O. Smith,
 *          Introduction to Digital Filters, « resonators »). La crête du résonateur vaut ~kick x a2 / 4096
 *          (simulé) : kick est réglé pour ~16000 quelle que soit la note.
 *   WAH    l'enveloppe du filtre MONTE en 20 blocs (~15 ms) puis redescend 2 fois plus lentement : « ouah ».
 *          Saturation / 4.
 *   COMB   après les filtres, une ligne à retard d'une période de la note bouclée sur elle-même (gain 0,9) avec un
 *          passe-bas d'un pôle dans la boucle : une corde métallique accordée (Karplus-Strong et filtres en peigne :
 *          J. O. Smith, Physical Audio Signal Processing). Retard fractionnaire (interpolation linéaire), max 255
 *          échantillons : juste au-dessus de ~175 Hz (fa 3), une octave trop haut en dessous. Saturation / 2.
 *
 * Mémoire de la partie (engine_t.mem, zéro au passage sur SFX) : la charge de WOW, les états du filtre doux
 *   (la voix n'a plus de place dans s[]) et les lignes de COMB : 8260 octets, sous ENG_MEM_PART. La ligne d'une
 *   voix est remise à zéro à chaque note de COMB (1 Kio : coût borné, dans le note_on).
 * Coût par échantillon, en plus d'ACID : WOW, RATCH, CRUSH ~0 ; GROWL 3 multiplications ; VOWEL un SVF ;
 *   RING une sinusoïde tabulée ; SING, WAH le filtre doux ; PING un SVF + le filtre doux ; COMB la ligne
 *   (2 lectures, ~4 multiplications) + le filtre doux. Par bloc : 1 à 2 divisions de plus (coefficients).
 * Calcul : entiers, 32 bits, pas de produit 64 bits ; tous les signaux bornés à +-43000 avant le 2e SVF.
 * État de la voix : comme ACID (s[0] s[1] s[2] s[4] s[5]) ; s[3] s[6] s[7] et ph[1] selon le mode. */

#define SFX_COMB_LEN 256
typedef struct {
    int32_t wow;                                        /* charge des accents de WOW (Q12) */
    int32_t fz[NVOICE][2];                              /* états du filtre doux */
    int32_t comb[NVOICE][SFX_COMB_LEN];                 /* lignes à retard de COMB */
} sfx_part_t;
ENG_MEM_FITS("SFX", sizeof(sfx_part_t));

static sfx_part_t *sfx_part(const track_t *t) { return (sfx_part_t *)ENG_MEM((uint32_t)(t - trk) % NPART); }

/* SVF de Simper (même calcul que tsvf_lp de dsp.c), qui rend aussi le passe-bande (v1) */
static inline int32_t sfx_svf(const tsvf_t *c, int32_t in, int32_t *ic1, int32_t *ic2, int32_t *bp)
{
    int32_t v3 = in - *ic2;
    int32_t v1 = (c->a1 * *ic1 + c->a2 * v3) >> 13;
    int32_t v2 = *ic2 + ((c->a2 * *ic1 + c->a3 * v3) >> 13);
    *ic1 = clamp(2 * v1 - *ic1, -150000, 150000);
    *ic2 = clamp(2 * v2 - *ic2, -150000, 150000);
    *bp = v1;
    return v2;
}

/* l'index du filtre (unités << 8 ; table SVF_G : 30 Hz x (16000 / 30)^(i / 127), gen_engine_tables.py) d'une
 * hauteur pitch16 (1/16 de demi-ton) : 1,1686 index par demi-ton -> 18,70 unités par 1/16 (1197 / 64) ; la 69
 * (la 440) tombe à 13915 (index 54,35 = 440 Hz). harm = 256 x 127 x ln(h) / ln(533) : h = 3 -> 5688, h = 4 -> 7178.
 * Hors du SVF_G de 44,1 kHz ce calcul resterait juste (la table est en Hz), sauf au-dessus de 0,45 FS (bornée). */
static inline int32_t sfx_cut_of_pitch(int32_t pitch16, int32_t harm)
{
    return ((pitch16 * 1197) >> 6) - 6730 + harm;
}

static void sfx_acidx_note_on(track_t *t, voice_t *v, int32_t mode)
{
    sfx_part_t *pm = sfx_part(t);
    uint32_t vi = (uint32_t)(v - t->v);
    sfx_acid_note_on(v);
    v->s[3] = v->s[6] = v->s[7] = 0;
    if (mode == SFX_WOW) {                              /* la charge se vide un peu à chaque note, monte sur un accent */
        pm->wow -= pm->wow >> 2;
        if (v->vel >= 120)
            pm->wow += (4096 - pm->wow) >> 1;
    }
    if (vi < NVOICE) {
        pm->fz[vi][0] = pm->fz[vi][1] = 0;
        if (mode == SFX_COMB)
            memset(pm->comb[vi], 0, sizeof pm->comb[vi]);
    }
}

static void sfx_acidx_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m, int32_t mode)
{
    const int16_t *p = t->p;
    sfx_part_t *pm = sfx_part(t);
    uint32_t vi = (uint32_t)(v - t->v) % NVOICE;
    int32_t cutp = clamp(p[P_E1], 0, 127), reso = clamp(p[P_E2], 0, 127), envamt = clamp(p[P_E3], 0, 127);
    int32_t decay = clamp(p[P_E4], 0, 127), accent = clamp(p[P_E5], 0, 127), drive = clamp(p[P_E6], 0, 127);
    int square = clamp(p[P_E7], 0, 127) >= 64, soft = mode >= SFX_SING;
    int32_t fenv = v->s[0], a1 = v->s[1], a2 = v->s[2], b1 = v->s[4], b2 = v->s[5], s6 = v->s[6], s7 = v->s[7];
    int32_t c3s1 = 0, c3s2 = 0, dq8 = 0, kick = 0, *fz = pm->fz[vi], *dl = pm->comb[vi];
    int32_t cut, amt, gq4, k1, fe12, env12;
    uint32_t ph = v->ph[0], ph1 = v->ph[1], inc = m->inc, inc1 = 0, i;
    tsvf_t c1, c2, chi, c3, cf;

    /* --- une fois par bloc : comme ACID, plus l'idée du mode --- */
    if (mode == SFX_WAH)                                /* redescend 2 fois plus lentement */
        fenv -= fenv / (2 * (2 + decay * decay / 16));
    else
        fenv -= fenv / (2 + decay * decay / 16);
    if (mode == SFX_RATCHET && v->gate && ++s6 >= 49 && s7 < 2) {   /* ~36 ms : 3 coups dans une double croche */
        s6 = 0;
        s7++;
        fenv = s7 == 1 ? 3 << 22 : 9 << 20;             /* 75 % puis 56 % : chaque coup un peu moins ouvert */
    }
    fe12 = fenv >> 12;                                  /* 0..4096 */
    env12 = fe12;
    if (mode == SFX_WAH) {                              /* montée de 20 blocs : l'enveloppe vue est fenv x rampe */
        if (s6 < 20)
            s6++;
        env12 = (fe12 * s6) / 20;
    }
    amt = (envamt * (128 * 127 - accent * (127 - (int32_t)v->vel))) / (127 * 128);
    cut = (cutp << 8) + (((m->pitch16 - 60 * 16) * 149) >> 4);
    if (mode == SFX_CRUSH)                              /* 8 marches */
        cut += ((amt * 96) * ((fenv >> 21) << 9)) >> 12;
    else
        cut += ((amt * 96) * env12) >> 12;
    cut += m->shape - (64 << 8);
    k1 = 8192 - reso * 8000 / 127;
    gq4 = 16 + drive * 2;

    switch (mode) {
    case SFX_WOW:                                       /* bosse lissée sur les accents, plus haute si la charge est pleine */
        s6 += ((v->vel >= 120 ? fenv : 0) - s6) >> 3;
        cut += ((s6 >> 12) * (16 * 256 + ((pm->wow * 24 * 256) >> 12))) >> 12;
        cut += (pm->wow * 8 * 256) >> 12;
        break;
    case SFX_GROWL:                                     /* deux jeux de coefficients, +-(10..20) unités autour de cut */
        tsvf_coef_k(&chi, cut + (10 << 8) + ((10 * 256 * fe12) >> 12), k1);
        break;
    case SFX_VOWEL:                                     /* 2e crête : +14 unités (~1 octave), bouge deux fois moins */
        tsvf_coef_k(&c3, cut - (((amt * 96) * fe12) >> 13) + (14 << 8), 400);
        c3s1 = v->s[3];
        c3s2 = s7;
        break;
    case SFX_RING:
        inc1 = sfx_scale_inc(inc, 6144u);               /* 1,5 x la note */
        break;
    case SFX_CRUSH:                                     /* la fréquence n'est relue que tous les 3 blocs */
        if (s6 == 0 || s6 >= 3) {
            s7 = cut;
            s6 = 0;
        }
        s6++;
        cut = s7;
        break;
    case SFX_SING:
        gq4 = 16 + drive;
        break;
    case SFX_PING:                                      /* résonateur 2 octaves au-dessus, Q ~400 (k = 10 / 4096) */
        tsvf_coef_k(&c3, sfx_cut_of_pitch(m->pitch16, 7178), 10);
        c3s1 = v->s[3];
        c3s2 = s7;
        if (s6 == 0) {                                  /* 1er bloc de la note : la pichenette */
            kick = clamp(16000 * 4096 / (c3.a2 | 1), 0, 120000);
            s6 = 1;
        }
        break;
    case SFX_WAH:
        gq4 = 16 + drive / 2;
        break;
    case SFX_COMB:                                      /* retard = une période : 2^32 / inc échantillons, en Q8, */
        dq8 = (int32_t)(0xFFFFFFFFu / ((inc >> 8) | 1u)) - 256;   /* - 1 : le retard du passe-bas de la boucle */
        dq8 = clamp(dq8, 2 << 8, (SFX_COMB_LEN - 2) << 8);
        gq4 = 16 + drive;
        break;
    default:
        break;
    }
    if (mode == SFX_GROWL)
        tsvf_coef_k(&c1, cut - (10 << 8) - ((10 * 256 * fe12) >> 12), k1);
    else if (mode == SFX_SING)                          /* résonance accordée sur le 3e harmonique */
        tsvf_coef_k(&c1, sfx_cut_of_pitch(m->pitch16, 5688), k1);
    else
        tsvf_coef_k(&c1, cut, k1);
    tsvf_coef_k(&c2, cut, 5793);
    if (soft)
        tsvf_coef_k(&cf, 113 << 8, 5793);               /* filtre doux : index 113 = ~8 kHz, Butterworth */

    /* --- par échantillon --- */
    for (i = 0; i < n; i++) {
        int32_t x = square ? osc_pulse(ph, inc, 0x80000000u) : osc_saw(ph, inc), y, bp;
        if (mode == SFX_GROWL) {                        /* l'onde choisit le jeu de coefficients (Q12) */
            int32_t f = (x + 32768) >> 4;
            tsvf_t c = c1;
            c.a1 += ((chi.a1 - c1.a1) * f) >> 12;
            c.a2 += ((chi.a2 - c1.a2) * f) >> 12;
            c.a3 += ((chi.a3 - c1.a3) * f) >> 12;
            y = sfx_svf(&c, x >> 3, &a1, &a2, &bp);
        } else {
            y = sfx_svf(&c1, x >> 3, &a1, &a2, &bp);
        }
        y = tsvf_lp(&c2, clamp(y >> 1, -43000, 43000), &b1, &b2);
        if (mode == SFX_VOWEL) {
            int32_t bp3;
            sfx_svf(&c3, x >> 3, &c3s1, &c3s2, &bp3);
            y = clamp(y + ((bp3 * 3) >> 3), -43000, 43000);
        } else if (mode == SFX_COMB) {                  /* y[n] = x + 0,9 x passe-bas(y[n - D]) */
            uint32_t w = (uint32_t)s6 & (SFX_COMB_LEN - 1);
            uint32_t r = (w - (uint32_t)(dq8 >> 8) + SFX_COMB_LEN) & (SFX_COMB_LEN - 1);
            int32_t d0 = dl[r], d1 = dl[(r - 1u) & (SFX_COMB_LEN - 1)];
            int32_t d = d0 + (((d1 - d0) * (dq8 & 255)) >> 8);
            s7 += (d - s7) >> 1;                        /* la corde s'éteint d'abord dans les aigus */
            y = clamp((y >> 1) + ((s7 * 3686) >> 12), -60000, 60000);
            dl[w] = y;
            s6 = (int32_t)((w + 1u) & (SFX_COMB_LEN - 1));
            y = clamp(y >> 1, -43000, 43000);
        }
        y = softclip((y * gq4) >> 1);
        if (mode == SFX_RING) {                         /* l'anneau après la saturation, moitié sec, moitié multiplié */
            int32_t r = (y * sine_i(ph1)) >> 15;
            ph1 += inc1;
            y = (y + r) >> 1;
        } else if (mode == SFX_PING) {                  /* ACID à 50 % + le « ting » */
            int32_t pb;
            sfx_svf(&c3, kick, &c3s1, &c3s2, &pb);
            kick = 0;
            y = (y >> 1) + soft_knee(pb, 16000);
        }
        if (soft)
            y = tsvf_lp(&cf, clamp(y, -32767, 32767), &fz[0], &fz[1]);
        y = clamp(y, -32767, 32767);
        ph += inc;
        out[i] += voice_amp(y, m, i);
    }
    v->ph[0] = ph;
    v->ph[1] = ph1;
    v->s[0] = fenv;
    v->s[1] = a1;
    v->s[2] = a2;
    v->s[4] = b1;
    v->s[5] = b2;
    v->s[6] = s6;
    v->s[7] = s7;
    if (mode == SFX_VOWEL || mode == SFX_PING) {
        v->s[3] = c3s1;
        v->s[7] = c3s2;
    }
}

/* ============================================================== le moteur --- */
static void sfx_note_on(track_t *t, voice_t *v)
{
    int32_t mode = clamp(t->p[P_E0], 0, SFX_NMODES - 1);
    if (!v->env && !v->env_out)                         /* voix neuve (pas un redéclenchement) : phases à 0 */
        v->ph[0] = v->ph[1] = 0;
    if (mode > SFX_ACID) {
        sfx_acidx_note_on(t, v, mode);
        return;
    }
    switch (mode) {
    case SFX_SCREECH:
        sfx_screech_note_on(v);
        break;
    case SFX_ACID:
        sfx_acid_note_on(v);
        break;
    default:
        sfx_metal_note_on(v);
        break;
    }
}

static void sfx_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    int32_t mode = clamp(t->p[P_E0], 0, SFX_NMODES - 1);
    if (mode > SFX_ACID) {
        sfx_acidx_render(t, v, out, n, m, mode);
        return;
    }
    switch (mode) {
    case SFX_SCREECH:
        sfx_screech_render(t, v, out, n, m);
        break;
    case SFX_ACID:
        sfx_acid_render(t, v, out, n, m);
        break;
    default:
        sfx_metal_render(t, v, out, n, m);
        break;
    }
}

/* les noms des paramètres du mode SCRCH (edit[] porte ceux de METAL) */
static const param_desc_t SFX_SCREECH_DESC[8] = {
    {"MODE", F_ENUM, 0, SFX_NMODES - 1, 0, N_SFX_MODE, 0},
    {"FILT", F_INT, 0, 127, 8, 0, 0},
    {"SWEEP", F_PCT, 0, 127, 64, 0, 0},
    {"DECAY", F_INT, 0, 127, 64, 0, 0},
    {"RESO", F_PCT, 0, 127, 127, 0, 0},
    {"DRIVE", F_PCT, 0, 127, 64, 0, 0},
    {"ROUGH", F_PCT, 0, 127, 64, 0, 0},
    {"SCOOP", F_PCT, 0, 127, 64, 0, 0},
};

/* les noms des paramètres du mode ACID (mêmes plages et défauts que edit[]) */
static const char *const N_SFX_WAVE[128] = {
    SFX_R8("SAW"), SFX_R8("SAW"), SFX_R8("SAW"), SFX_R8("SAW"), SFX_R8("SAW"), SFX_R8("SAW"), SFX_R8("SAW"),
    SFX_R8("SAW"), SFX_R8("SQUARE"), SFX_R8("SQUARE"), SFX_R8("SQUARE"), SFX_R8("SQUARE"), SFX_R8("SQUARE"),
    SFX_R8("SQUARE"), SFX_R8("SQUARE"), SFX_R8("SQUARE")};
static const param_desc_t SFX_ACID_DESC[8] = {
    {"MODE", F_ENUM, 0, SFX_NMODES - 1, 0, N_SFX_MODE, 0},
    {"CUT", F_INT, 0, 127, 8, 0, 0},
    {"RESO", F_PCT, 0, 127, 64, 0, 0},
    {"ENV", F_PCT, 0, 127, 64, 0, 0},
    {"DECAY", F_INT, 0, 127, 127, 0, 0},
    {"ACCNT", F_PCT, 0, 127, 64, 0, 0},
    {"DRIVE", F_PCT, 0, 127, 64, 0, 0},
    {"WAVE", F_ENUM, 0, 127, 64, N_SFX_WAVE, 0},
};

static const param_desc_t *sfx_desc(const track_t *t, uint32_t k)
{
    int32_t mode = clamp(t->p[P_E0], 0, SFX_NMODES - 1);
    if (k < 1u || k >= 8u)
        return 0;
    if (mode == SFX_SCREECH)
        return &SFX_SCREECH_DESC[k];
    if (mode >= SFX_ACID)                               /* ACID et ses variantes : les mêmes potards */
        return &SFX_ACID_DESC[k];
    return 0;
}

static const preset_t SFX_PRESETS[] = {
    /* MODE | METAL : RATIO INDEX DECAY SUST FDBK FINE VEL | SCRCH : FILT SWEEP DECAY RESO DRIVE ROUGH SCOOP */
    {"BELL", {0, 48, 78, 104, 0, 0, 64, 60}, {0, 110, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},
    {"METAL", {0, 127, 92, 127, 127, 20, 64, 30}, {20, 90, 100, 80}, 0, 0, FX(0, 30, 30, 60), PAT(5)},
    {"SCREAM", {1, 90, 70, 45, 110, 80, 90, 45}, {0, 34, 0, 16}, 0, 0, FX(0, 0, 25, 30), PAT(5)},
    {"SHRIEK", {1, 100, 50, 28, 120, 110, 50, 20}, {0, 26, 0, 12}, 0, 0, FX(0, 0, 30, 25), PAT(5)},
    {"BANSHEE", {1, 86, 100, 70, 105, 70, 115, 80}, {0, 50, 0, 25}, 0, 0, FX(0, 20, 30, 45), PAT(5)},
    /* les 4 directions écoutées autour de SCREAM (proto/sfx_wav.c, session du 2026-12-15) */
    {"STRIDENT", {1, 104, 70, 45, 127, 80, 90, 45}, {0, 34, 0, 16}, 0, 0, FX(0, 0, 25, 30), PAT(5)},
    {"SEC", {1, 90, 70, 22, 110, 80, 90, 45}, {0, 18, 0, 6}, 0, 0, FX(0, 0, 25, 30), PAT(5)},
    {"CRI", {1, 90, 90, 75, 110, 80, 127, 95}, {0, 40, 70, 45}, 0, 0, FX(0, 0, 25, 30), PAT(5)},   /* tenu : SUS 70 */
    {"SALE", {1, 90, 70, 45, 110, 127, 90, 45}, {0, 34, 0, 16}, 0, 0, FX(0, 0, 25, 30), PAT(5)},
    /* ACID : CUT RESO ENV DECAY ACCNT DRIVE WAVE */
    {"ACID", {2, 70, 120, 90, 40, 80, 60, 0}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},
    {"ACID SQR", {2, 74, 122, 100, 35, 80, 90, 127}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},
    {"ACID HI", {2, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    /* les variantes d'ACID : les réglages d'ACID HI, seul le MODE change (écoutées le 2026-12-15) */
    {"WOW", {SFX_WOW, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"RATCHET", {SFX_RATCHET, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"GROWL", {SFX_GROWL, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"VOWEL", {SFX_VOWEL, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"RING", {SFX_RING, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"CRUSH", {SFX_CRUSH, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"SING", {SFX_SING, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"PING", {SFX_PING, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"WAH", {SFX_WAH, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"COMB", {SFX_COMB, 90, 127, 70, 25, 90, 110, 0}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
};

static const engine_t ENG_SFX = {
    .name = "SFX",
    .page_title = {"SFX", "TONE"},
    .edit = {
        {"MODE", F_ENUM, 0, SFX_NMODES - 1, 0, N_SFX_MODE, 0},
        {"RATIO", F_ENUM, 0, 127, 8, N_SFX_RATIO, 0},
        {"INDEX", F_INT, 0, 127, 64, 0, 0},
        {"DECAY", F_INT, 0, 127, 64, 0, 0},
        {"SUST", F_PCT, 0, 127, 127, 0, 0},
        {"FDBK", F_PCT, 0, 127, 64, 0, 0},
        {"FINE", F_INT, 0, 127, 64, 0, 0},
        {"VEL", F_PCT, 0, 127, 64, 0, 0},
    },
    .presets = SFX_PRESETS,
    .npresets = NELEM(SFX_PRESETS),
    .note_on = sfx_note_on,
    .render = sfx_render,
    .desc = sfx_desc,
    .knob = {P_E1, P_E2, P_E3, P_E4},
    .mem = sizeof(sfx_part_t),
};
