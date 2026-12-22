/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* TOXIC (ex-SFX ; les noms internes gardent le préfixe sfx_) : moteur de bruitages pour le live (tekno / mental) : sons stridents, cris, acid, métal, lasers, sirènes.
 * Spécification : docs/sfx-structure.md (structure validée le 2026-12-18). Pas encore branché dans le firmware :
 * prototype WAV dans proto/sfx_wav.c.
 *
 * ================================================================ la chaîne d'une voix (ordre fixe) ===
 *
 *   OSC ──> MIX ──> FILTRE ──> DRIVE ──> (PING, filtre doux) ──> RING ──> ROUGH ──> AMPLI (enveloppe de Felucca)
 *    ^ hauteur : note + PITCH + FINE - SCOOP + MOD + vibrato de ROUGH
 *                        ^ fréquence : CUT (suit la note à 50 %) + enveloppe du filtre (ENV, DECAY, ACCNT)
 *
 * Pourquoi cet ordre (docs/sfx-structure.md § 2) : le filtre AVANT la saturation (la crête de résonance poussée
 * dans la saturation fait le « squelch » et le cri) ; RING après DRIVE (on multiplie un signal déjà riche :
 * plus métallique) ; ROUGH après DRIVE (le tremblement reste audible).
 *
 * ================================================================ les réglages ===
 *
 *   EDIT (t->p[], 0..127, aussi pilotables en MIDI et par la matrice) :
 *     E0 CUT    fréquence du filtre            E4 SCOOP  la note part jusqu'à 1 octave plus bas, remonte en ~25 ms
 *     E1 RESO   résonance                      E5 ROUGH  rugosité à ~70 Hz : tremblement + vibrato (le cri)
 *     E2 ENV    ampleur de l'enveloppe filtre  E6 AMNT   MOD : écart de hauteur, 0..48 demi-tons
 *     E3 DECAY  refermeture (~1,5 ms .. 0,75 s) E7 SPEED MOD : durée de la chute / montée, vitesse sirène / hasard
 *   E0..E3 sont aussi les 4 potards HOME de Felucca (engine_t.knob).
 *
 *   PATCH (sfx_patch_t, 16 octets par piste) : tout le reste du son.
 *     OSC  wave (SAW SQR FM NOISE MASK), pitch (+-24 demi-tons, 64 = 0), fine (+-50 centièmes, 64 = 0),
 *          ratio et index : FM (rapport, indice) ; MASK (n° du masque de départ 0..31, ampleur du balayage)
 *     MOD  mod_type (OFF DROP RISE SIREN RAND OPEN MORPH), mod_shape (courbe : douce .. droite .. brusque),
 *          mod_delay (DELAY : attente avant le mouvement)
 *     MIX  osc (niveau de l'onde), noise (niveau du bruit blanc), ring (part du signal multiplié)
 *     FILT ftype (LP BP HP), accent (part de ENV donnée par la vélocité), algo (variante d'ACID, LP seulement)
 *     FX   drive (saturation dans la voix)
 *     PRST tag (catégorie du preset, pour l'interface ; ne change pas le son)
 *   Enveloppe de volume, LFO, CRUSH, DELAY, REVERB, PAN, SPREAD, VOLUME : réglages de la piste de Felucca.
 *
 * ================================================================ le patch : de l'interface au son ===
 *
 *   La boucle principale écrit sfx_patch_ui[piste] puis augmente sfx_patch_seq[piste] (sfx_patch_write,
 *   sfx_patch_poke). Au début de chaque bloc, le rendu audio (hook block) voit que le compteur a changé et recopie
 *   le patch dans sa propre copie (sfx_part_t.pa). Ni verrou ni attente ; le rendu lit toujours un patch complet.
 *   Un patch entier (chargement d'un preset) s'écrit sous SFX_CRIT_BEGIN / END (fm1_irq_off / on dans le firmware) ;
 *   un seul octet (un potard) n'en a pas besoin : l'écriture d'un octet est atomique.
 *
 * ================================================================ les filtres (FILT, TYPE) ===
 *
 *   Briques : SVF trapézoïdal d'A. Simper (tsvf_* de engines/src/dsp.c), « Introduction to Digital Filters »
 *   de J. O. Smith (https://ccrma.stanford.edu/~jos/filters/) pour la mise en cascade et les résonateurs.
 *   LP  « acid » : 4 pôles (24 dB / oct) = deux SVF en série, le 1er résonant (k = 2 - RESO x 1,95 : Q 0,5 .. ~21),
 *       le 2e Butterworth (k = 1,41) ; entrée / 8. L'enveloppe SAUTE à 1 à chaque note et décroît : le filtre part
 *       de CUT et s'ouvre au-dessus (ENV 127 = +48 unités, ~3,5 octaves).
 *   BP  « cri » : un SVF, sortie passe-bande + 1/4 de passe-bas (la crête, un peu de corps) ; entrée / 2.
 *       L'enveloppe MONTE en ~6 ms puis redescend : le filtre monte JUSQU'À CUT puis se referme de ENV
 *       (jusqu'à ~2,6 octaves sous CUT). ACCNT n'agit pas : la vélocité est déjà dans ce calcul (celui de SCRCH).
 *   HP  nouveau : un SVF résonant (Q 0,5 .. ~7), sortie passe-haut v0 - k.v1 - v2 (Simper) ; entrée / 2.
 *       Enveloppe comme LP : le filtre part de CUT et MONTE (le son s'amincit à chaque note).
 *   Repliement : SAW et SQR limitées en bande (polyBLEP, V. Välimäki) ; la saturation replie un peu au-dessus de
 *   22 kHz, sans suréchantillonnage (trop cher ici ; accepté pour ces sons agressifs, CLAUDE.md). Le bruit et la
 *   FM ne sont pas limités en bande : voulu.
 *
 * ================================================================ niveaux (Q15) ===
 *
 *   onde +-32768 -> MIX borné à +-32768 -> LP : / 8, états +-150000, / 2 et borné à +-43000 avant le 2e SVF ;
 *   BP, HP : / 2, sortie <= ~200000 -> DRIVE (gain 1 .. 17, Q4 ; 43000 x 270 et 200000 x 270 < 2^31) -> softclip
 *   <= 32767 -> RING, ROUGH (gains <= 1) -> borné à +-32767 -> voice_amp : crête <= VOICE_FS (24000).
 *
 * ================================================================ temps réel ===
 *
 *   Entiers uniquement, phases en uint32_t, AUCUNE multiplication 64 bits (bsp/docs/CPU.md), pas de division par
 *   échantillon (seulement par bloc : coefficients des filtres, décroissances). Coût borné : chaque étage est une
 *   boucle de CTL échantillons sans test à l'intérieur ; le chemin (onde, filtre, variante, étages allumés) est
 *   choisi UNE fois par bloc, et un étage réglé à 0 (NOISE, RING, ROUGH, MOD) est sauté (docs/sfx-structure.md § 7).
 *   Le signal passe d'un étage à l'autre dans sfx_part_t.buf (un tampon par piste : une piste est rendue par un
 *   seul cœur, même avec le 2e cœur actif).
 *
 * État d'une voix : voice_t (ph[0] onde, ph[1] LFO de ROUGH, ph[2] modulateur FM ; s[0] enveloppe du filtre Q24,
 *   s[1] s[2] 1er SVF, s[3] graine du hasard de ROUGH, s[4] s[5] 2e SVF, s[6] 1 = enveloppe BP en attaque,
 *   s[7] enveloppe du SCOOP Q24) + sfx_vx_t dans la mémoire de la piste (MOD, FM, RING, bruit, variantes). */

/* ================================================================ le patch --- */
enum { SFX_SAW, SFX_SQR, SFX_FM, SFX_NOISE, SFX_MASK, SFX_NWAVE };   /* MASK ajoutée en dernier : sauvegardes */
enum { SFX_MOD_OFF, SFX_MOD_DROP, SFX_MOD_RISE, SFX_MOD_SIREN, SFX_MOD_RAND, SFX_MOD_OPEN, SFX_MOD_MORPH, SFX_NMOD };
enum { SFX_LP, SFX_BP, SFX_HP, SFX_NFILT };
enum { SFX_ACID, SFX_WOW, SFX_GROWL, SFX_VOWEL, SFX_CRUSH, SFX_SING, SFX_PING, SFX_WAH, SFX_COMB, SFX_NALGO };
enum { SFX_TAG_NONE, SFX_TAG_METAL, SFX_TAG_CRI, SFX_TAG_ACID, SFX_TAG_FX, SFX_TAG_NOISE, SFX_NTAG };

static const char *const N_SFX_WAVE[] = {"SAW", "SQR", "FM", "NOISE", "MASK"};
static const char *const N_SFX_MOD[] = {"OFF", "DROP", "RISE", "SIREN", "RAND", "OPEN", "MORPH"};
static const char *const N_SFX_FILT[] = {"LP", "BP", "HP"};
static const char *const N_SFX_ALGO[] = {"ACID", "WOW", "GROWL", "VOWEL", "CRUSH", "SING", "PING", "WAH", "COMB"};
static const char *const N_SFX_TAG[] = {"-", "METAL", "CRI", "ACID", "FX", "NOISE"};
static const char *const N_SFX_RATIO[] = {"0.5", "1", "1.5", "2", "2.5", "3", "3.5", "4",
                                          "5", "6", "7", "8", "9", "11", "13", "1.41"};

/* Les valeurs « potard » vont de 0 à 127 ; les choix (wave, ratio, mod_type, ftype, algo, tag) sont des numéros.
 * L'ordre des champs est celui des pages de l'interface. Ne pas réordonner une fois le patch sauvegardé en flash. */
typedef struct {
    uint8_t wave, pitch, fine, ratio, index;   /* OSC */
    uint8_t mod_type, mod_shape;               /* MOD (AMNT et SPEED sont dans EDIT) */
    uint8_t osc, noise, ring;                  /* MIX (ROUGH est dans EDIT) */
    uint8_t ftype, accent, algo;               /* FILT (CUT RESO ENV DECAY sont dans EDIT) */
    uint8_t drive;                             /* FX */
    uint8_t tag;                               /* PRST */
    uint8_t mod_delay;                         /* MOD : attente avant le mouvement (0 = tout de suite .. ~3,8 s,
                                                * 127 = REL : au lâcher de la touche) ;
                                                * en dernier : c'était l'octet libre, l'ordre des autres ne bouge pas */
} sfx_patch_t;
_Static_assert(sizeof(sfx_patch_t) == 16, "sfx_patch_t : 16 octets");

/* un patch neutre : une scie qui passe par le filtre LP, sans rien d'autre */
#define SFX_PATCH(w, pi, fi, ra, ix, mt, ms, os, no, ri, ft, ac, al, dr, tg) \
    {(w), (pi), (fi), (ra), (ix), (mt), (ms), (os), (no), (ri), (ft), (ac), (al), (dr), (tg), 0}
/* le même, avec une attente avant MOD (DELAY, 0..126 ; SFX_DELAY_REL = au relâchement de la touche) */
#define SFX_DELAY_REL 127
#define SFX_PATCH_DL(w, pi, fi, ra, ix, mt, ms, os, no, ri, ft, ac, al, dr, tg, dl) \
    {(w), (pi), (fi), (ra), (ix), (mt), (ms), (os), (no), (ri), (ft), (ac), (al), (dr), (tg), (dl)}
static const sfx_patch_t SFX_PATCH_DEFAULT =
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 64, SFX_TAG_NONE);

/* la section critique d'une écriture de plusieurs octets (le firmware la définit : fm1_irq_off / fm1_irq_on) */
#ifndef SFX_CRIT_BEGIN
#define SFX_CRIT_BEGIN() ((void)0)
#define SFX_CRIT_END() ((void)0)
#endif

static sfx_patch_t sfx_patch_ui[NPART];        /* écrit par la boucle principale seulement */
static volatile uint32_t sfx_patch_seq[NPART]; /* +1 à chaque écriture ; 0 = jamais écrit (patch neutre) */

/* (boucle principale) un patch entier, par exemple au chargement d'un preset */
static inline void sfx_patch_write(uint32_t part, const sfx_patch_t *pa)
{
    part %= NPART;
    SFX_CRIT_BEGIN();
    sfx_patch_ui[part] = *pa;
    sfx_patch_seq[part]++;
    SFX_CRIT_END();
}

/* (boucle principale) un seul octet, par exemple un potard : field = offsetof(sfx_patch_t, champ) */
static inline void sfx_patch_poke(uint32_t part, uint32_t field, uint8_t val)
{
    part %= NPART;
    if (field < sizeof(sfx_patch_t)) {
        ((uint8_t *)&sfx_patch_ui[part])[field] = val;
        sfx_patch_seq[part]++;
    }
}

/* ================================================================ la mémoire de la piste --- */
#define SFX_COMB_LEN 256

typedef struct {               /* ce qui ne tient pas dans voice_t (3 phases, 8 cases) */
    int32_t menv;              /* MOD DROP / RISE / OPEN : ce qui reste à parcourir (Q24, 1 -> 0) */
    int32_t mdel;              /* MOD : blocs d'attente restants (DELAY) avant que le mouvement commence */
    uint32_t mph;              /* MOD SIREN / RAND : phase, avancée une fois par bloc */
    int32_t mval, mtgt;        /* MOD RAND : décalage courant (1/16 demi-ton, Q8) et visé (1/16 demi-ton) */
    int32_t nseed;             /* bruit blanc et tirages de RAND (xorshift, jamais 0) */
    int32_t kprev;             /* FM : indice du bloc précédent (rampe sur le bloc, pas de clic) ;
                                * MASK : position jouée, 1/16 de masque (-1 = à choisir) */
    int32_t mdc;               /* MASK : moyenne glissante (Q8) retirée du signal : le filtre anti-DC */
    uint32_t rph;              /* RING : phase de la sinusoïde */
    int32_t va, vb;            /* variantes : WOW bosse ; CRUSH compteur, fréquence tenue ; PING coup donné ;
                                * WAH rampe ; COMB position d'écriture, passe-bas de la boucle */
    int32_t f3[2];             /* 3e SVF : VOWEL, PING */
    int32_t fz[2];             /* filtre doux */
} sfx_vx_t;

typedef struct {
    sfx_patch_t pa;            /* la copie du patch lue par le rendu */
    uint32_t seen;             /* le sfx_patch_seq recopié */
    int32_t valid;             /* 0 = pas encore recopié (la mémoire est mise à zéro au passage sur SFX) */
    int32_t wow;               /* WOW : charge des accents (Q12), commune à la piste */
    int32_t buf[CTL];          /* le signal entre deux étages */
    sfx_vx_t vx[NVOICE];
    int32_t comb[NVOICE][SFX_COMB_LEN];        /* lignes à retard de COMB */
} sfx_part_t;
ENG_MEM_FITS("TOXIC", sizeof(sfx_part_t));

/* la mémoire de la piste, avec le patch à jour (recopié s'il a changé : quelques octets, coût borné) */
static sfx_part_t *sfx_sync(const track_t *t)
{
    uint32_t part = (uint32_t)(t - trk) % NPART, seq = sfx_patch_seq[part];
    sfx_part_t *pm = (sfx_part_t *)ENG_MEM(part);
    if (!pm->valid || pm->seen != seq) {
        sfx_patch_t *pa = &pm->pa;
        *pa = seq ? sfx_patch_ui[part] : SFX_PATCH_DEFAULT;
        /* bornés une fois ici : le rendu s'en sert comme index de tableaux */
        pa->wave %= SFX_NWAVE;
        pa->ratio &= pa->wave == SFX_MASK ? 31 : 15;   /* MASK : 32 masques (2 banques) */
        pa->mod_type %= SFX_NMOD;
        pa->ftype %= SFX_NFILT;
        pa->algo %= SFX_NALGO;
        pa->tag %= SFX_NTAG;
        pa->pitch &= 127;
        pa->fine &= 127;
        pa->index &= 127;
        pa->mod_shape &= 127;
        pa->osc &= 127;
        pa->noise &= 127;
        pa->ring &= 127;
        pa->accent &= 127;
        pa->drive &= 127;
        pa->mod_delay &= 127;
        pm->seen = seq;
        pm->valid = 1;
    }
    return pm;
}

static uint32_t sfx_vi(const track_t *t, const voice_t *v) { return (uint32_t)(v - t->v) % NVOICE; }

/* ================================================================ petites briques --- */
/* RATIO de la FM : 16 rapports (Q12, 4096 = 1) ; 1.41 = racine de 2 (inharmonique : cloches) */
static const uint16_t SFX_RATIO_Q12[16] = {2048, 4096, 6144, 8192, 10240, 12288, 14336, 16384,
                                           20480, 24576, 28672, 32768, 36864, 45056, 53248, 5793};

/* inc x r / 4096 en 32 bits (r < 2^16), sans produit 64 bits */
static inline uint32_t sfx_scale_inc(uint32_t inc, uint32_t r)
{
    return (inc >> 12) * r + (((inc & 4095u) * r) >> 12);
}

/* un niveau 0..127 en gain Q7 : 127 = exactement 128 (x 1), pour que OSC à fond laisse l'onde intacte */
static inline int32_t sfx_gain7(int32_t lvl) { return lvl + (lvl == 127); }

/* l'index du filtre (unités << 8 ; table SVF_G : 30 Hz x (16000 / 30)^(i / 127), gen_engine_tables.py) d'une
 * hauteur pitch16 (1/16 de demi-ton) : 1,1686 index par demi-ton -> 18,70 unités par 1/16 (1197 / 64) ; la 69
 * (la 440) tombe à 13915 (index 54,35 = 440 Hz). harm = 256 x 127 x ln(h) / ln(533) : h = 3 -> 5688, h = 4 -> 7178. */
static inline int32_t sfx_cut_of_pitch(int32_t pitch16, int32_t harm)
{
    return ((pitch16 * 1197) >> 6) - 6730 + harm;
}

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

/* la courbe de MOD : e (Q12, 4096 -> 0) déformée selon SHAPE 0..127.
 *   0 « douce » : e^2 (va vite au début puis ralentit, comme une exponentielle) ; 64 : droite ;
 *   127 « brusque » : 1 - (1 - e)^2 (reste en haut, puis tombe d'un coup). Formule à nous (pas dans les références). */
static int32_t sfx_curve(int32_t e, int32_t shape)
{
    int32_t f = 4096 - e;
    if (shape < 64)
        return e + ((((e * e) >> 12) - e) * (64 - shape) >> 6);
    return e + (((4096 - ((f * f) >> 12)) - e) * (shape - 64) / 63);
}

/* la forme de la sirène, 0..4096, qui part de 0 : SHAPE 0 sinus (1 - cos) / 2, 64 triangle, 127 carré */
static int32_t sfx_siren(uint32_t ph, int32_t shape)
{
    int32_t sn = (32767 - sine_i(ph + 0x40000000u)) >> 4;  /* 0..4095 */
    int32_t tr = (osc_tri(ph) + 32768) >> 4;               /* 0..4095 */
    int32_t sq = (ph >> 31) ? 4096 : 0;
    if (shape < 64)
        return sn + (((tr - sn) * shape) >> 6);
    return tr + ((sq - tr) * (shape - 64) / 63);
}

/* RAND : une hauteur tirée au hasard, en demi-tons entiers (0 .. AMNT), rendue en 1/16 de demi-ton */
static int32_t sfx_rand_target(sfx_vx_t *x, int32_t amount)
{
    int32_t semis = amount * 48 / 127;
    return (int32_t)(((noise32(&x->nseed) >> 16) * (uint32_t)(semis + 1)) >> 16) * 16;
}

/* ================================================================ MOD : le mouvement de la hauteur --- */
/* Une fois par bloc ; rend le décalage de hauteur en 1/16 de demi-ton. Repart à chaque note (sfx_note_on).
 *   DROP  part de +AMNT et descend jusqu'à la note en un temps SPEED : laser, « piou ».
 *   RISE  part de la note et monte de AMNT en un temps SPEED, puis reste en haut : montée avant un drop.
 *   SIREN oscille entre la note et +AMNT, à la vitesse SPEED (0,26 .. 41 Hz), forme selon SHAPE.
 *   RAND  saute à une hauteur au hasard (0 .. AMNT demi-tons) à la vitesse SPEED ; SHAPE : glissé .. marches.
 *   OPEN  comme RISE, mais c'est le FILTRE qui monte (AMNT 127 = +48 unités, ~3,5 octaves, comme ENV) : la note
 *         ne bouge pas, le son devient plus brillant et plus perçant. La valeur rendue est en 1/16 de demi-ton
 *         comme les autres ; sfx_render la convertit en unités du filtre (x 16 : 768 -> 48 << 8).
 *   MORPH (onde MASK seulement) : va-et-vient lent entre le masque RATIO et AMNT masques au-dessus (127 = 15), à la
 *         vitesse SPEED, forme selon SHAPE (calcul de SIREN) : le son évolue tant que la note est tenue. La note ne
 *         bouge pas ; sfx_render passe la valeur à l'OSC (avec les autres ondes : sans effet).
 * DELAY (patch) : MOD attend d'abord D^2 x 43 / 128 blocs (0 .. ~3,8 s ; 64 -> ~1 s), puis commence. Pendant
 *   l'attente, aucun mouvement (décalage 0) : un sweep qui arrive « quelques secondes après le début ».
 *   DELAY 127 = REL (SFX_DELAY_REL) : MOD attend que la touche soit LÂCHÉE (v->gate à 0, voice.c), puis part ;
 *   la note tient tant que la touche est enfoncée, le sweep se fait pendant le relâchement de l'enveloppe de
 *   volume (demande du 2026-12-21). Le relâchement (REL) du preset doit être assez long pour l'entendre.
 * Durée de DROP / RISE : 2 + (127 - SPEED)^2 / 4 blocs (~1,5 ms .. ~2,9 s ; SPEED haut = rapide).
 * Vitesse de SIREN / RAND : la phase avance par bloc de pitch_inc(SPEED x 88 / 127 notes), une fréquence 32 fois
 * plus basse que la note (un bloc = 32 échantillons) : note 0 (8,18 Hz) -> 0,26 Hz, note 88 (1319 Hz) -> 41 Hz. */
static int32_t sfx_mod(sfx_vx_t *x, uint32_t type, int32_t shape, int32_t amount, int32_t speed)
{
    int32_t a16 = amount * (48 * 16) / 127, u, slow = 127 - speed;
    uint32_t prev;
    if (x->mdel > 0) {                                  /* DELAY : on attend encore */
        x->mdel--;
        return 0;
    }
    switch (type) {
    case SFX_MOD_DROP:
    case SFX_MOD_RISE:
    case SFX_MOD_OPEN:
        u = sfx_curve(x->menv >> 12, shape);
        x->menv -= (1 << 24) / (2 + slow * slow / 4);
        if (x->menv < 0)
            x->menv = 0;
        return type == SFX_MOD_DROP ? (a16 * u) >> 12 : (a16 * (4096 - u)) >> 12;   /* RISE, OPEN : monte */
    case SFX_MOD_SIREN:
    case SFX_MOD_MORPH:
        u = sfx_siren(x->mph, shape);
        x->mph += pitch_inc((uint32_t)(speed * (88 * 16) / 127));
        return (a16 * u) >> 12;
    case SFX_MOD_RAND:
        prev = x->mph;
        x->mph += pitch_inc((uint32_t)(speed * (88 * 16) / 127));
        if (x->mph < prev)                              /* un tour de plus : nouvelle hauteur */
            x->mtgt = sfx_rand_target(x, amount);
        /* glissé vers la cible : g = 64 / 4096 par bloc (SHAPE 0, ~47 ms) .. 4096 / 4096 (SHAPE 127, en marche) */
        x->mval += ((x->mtgt * 256 - x->mval) * (64 + shape * shape / 4)) >> 12;
        return x->mval >> 8;
    default:
        return 0;
    }
}

/* ================================================================ le moteur --- */
/* LFO de rugosité : ~70 Hz, incrément de phase = 70 / FS x 2^32 (constante calculée à la compilation) */
#define SFX_ROUGH_INC ((uint32_t)((70ull << 32) / FS))

static void sfx_note_on(track_t *t, voice_t *v)
{
    sfx_part_t *pm = sfx_sync(t);
    const sfx_patch_t *pa = &pm->pa;
    uint32_t vi = sfx_vi(t, v);
    sfx_vx_t *x = &pm->vx[vi];
    uint32_t algo = pa->ftype == SFX_LP ? pa->algo : SFX_ACID;

    if (!v->env && !v->env_out) {                       /* voix neuve (pas un redéclenchement) : tout à zéro */
        v->ph[0] = v->ph[1] = v->ph[2] = 0;
        v->s[1] = v->s[2] = v->s[4] = v->s[5] = 0;
        x->rph = 0;
    }
    /* enveloppe du filtre : LP et HP sautent à 1 (attaque franche) ; BP part de 0 et monte en ~6 ms (le cri) */
    v->s[0] = pa->ftype == SFX_BP ? 0 : 1 << 24;
    v->s[6] = pa->ftype == SFX_BP;
    v->s[7] = 1 << 24;                                  /* SCOOP part de son maximum */
    v->s[3] = (int32_t)(v->age * 2654435761u) | 1;      /* graine du hasard de ROUGH (jamais 0 : xorshift) */
    x->nseed = (int32_t)((v->age + 1u) * 1103515245u) | 1;
    x->kprev = pa->wave == SFX_MASK ? -1 : 0;           /* FM : l'indice monte en un bloc, sans clic ;
                                                         * MASK : -1 = le masque sera choisi au 1er bloc */
    /* MOD repart */
    x->menv = 1 << 24;
    /* DELAY : 0 .. 5333 blocs (~3,8 s) ; REL : « pour toujours » (2^30 blocs, ~9 jours), jusqu'au lâcher (sfx_render) */
    x->mdel = pa->mod_delay == SFX_DELAY_REL ? 1 << 30 : (int32_t)pa->mod_delay * pa->mod_delay * 43 / 128;
    x->mph = 0;
    x->mtgt = pa->mod_type == SFX_MOD_RAND ? sfx_rand_target(x, clamp(t->p[P_E6], 0, 127)) : 0;
    x->mval = x->mtgt * 256;
    /* variantes */
    x->va = x->vb = 0;
    x->f3[0] = x->f3[1] = 0;
    x->fz[0] = x->fz[1] = 0;
    if (algo == SFX_WOW) {                              /* la charge se vide un peu à chaque note, monte sur un accent */
        pm->wow -= pm->wow >> 2;
        if (v->vel >= 120)
            pm->wow += (4096 - pm->wow) >> 1;
    }
    if (algo == SFX_COMB)                               /* 1 Kio : coût borné, une fois par note */
        memset(pm->comb[vi], 0, sizeof pm->comb[vi]);
}

/* ---------------------------------------------------------------- OSC --- */
/* SAW, SQR : polyBLEP (osc_saw, osc_pulse de dsp.c). NOISE : bruit blanc (xorshift32).
 * FM : 2 opérateurs en modulation de phase (J. M. Chowning, JAES 21, 1973 ; J. O. Smith III, Spectral Audio Signal
 *   Processing, « FM Synthesis ») : out = sin(2 pi f t + I x sin(2 pi f x RATIO t)), K = I / (2 pi) x 2^17 pour un
 *   modulateur Q15. INDEX 0..127 -> K = INDEX^2 x 10 (I max ~7,7 rad). L'enveloppe du filtre fait aussi descendre
 *   l'indice : avec ENV 127, il va de INDEX à 0 au rythme de DECAY (un son brillant au départ, qui s'éteint) ; ACCNT
 *   le fait dépendre de la vélocité. Rampe de K sur le bloc (pas de clic). Pas de feedback (retiré, spécification). */
/* MASK : synthèse « bitmask » (idée du Kodamo MASK1 : une sinusoïde coupée en tranches, chaque tranche modifiée ;
 * algorithme et masques à nous, rien de repris). La période est coupée en 16 tranches (ph >> 28). Le masque dit,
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

static void sfx_osc(const sfx_patch_t *pa, voice_t *v, sfx_vx_t *x, int32_t *b, uint32_t n, uint32_t inc,
                    const vmod_t *m, int32_t env, int32_t fe12)
{
    uint32_t ph = v->ph[0], i;
    switch (pa->wave) {
    case SFX_SQR:
        for (i = 0; i < n; i++, ph += inc)
            b[i] = osc_pulse(ph, inc, 0x80000000u);
        break;
    case SFX_NOISE:
        for (i = 0; i < n; i++)
            b[i] = (int32_t)noise32(&x->nseed) >> 16;
        ph += inc * n;
        break;
    case SFX_MASK:
        sfx_mask_run(pa, v, x, b, n, inc, m, env, fe12);
        return;                                         /* la phase est rangée par sfx_mask_run */
    case SFX_FM: {
        uint32_t mph = v->ph[2], minc = sfx_scale_inc(inc, SFX_RATIO_Q12[pa->ratio]);
        int32_t idx = clamp(pa->index + ((m->shape - (64 << 8)) >> 8), 0, 127);
        int32_t k1 = idx * idx * 10, k0 = x->kprev;                              /* <= 161290 */
        int32_t vq = 128 * 127 - pa->accent * (127 - (int32_t)v->vel);          /* 0..16256 : l'accent */
        k1 = (k1 * (4096 - env * (4096 - fe12) / 127)) >> 12;                    /* l'enveloppe */
        k1 = (k1 * (vq >> 2)) >> 12;
        for (i = 0; i < n; i++) {
            int32_t k = k0 + (((k1 - k0) * (int32_t)i) >> CTL_LOG2);
            b[i] = sine_i(ph + (uint32_t)mul_wrap(sine_i(mph), k));
            mph += minc;
            ph += inc;
        }
        v->ph[2] = mph;
        x->kprev = k1;
        break;
    }
    default:
        for (i = 0; i < n; i++, ph += inc)
            b[i] = osc_saw(ph, inc);
        break;
    }
    v->ph[0] = ph;
}

/* ---------------------------------------------------------------- MIX --- */
/* onde x OSC + bruit blanc x NOISE, bornée à +-32768 (la marge d'entrée des filtres) */
static void sfx_mix(const sfx_patch_t *pa, sfx_vx_t *x, int32_t *b, uint32_t n)
{
    int32_t og = sfx_gain7(pa->osc), ng = sfx_gain7(pa->noise);
    uint32_t i;
    if (!ng) {
        for (i = 0; i < n; i++)
            b[i] = (b[i] * og) >> 7;
        return;
    }
    for (i = 0; i < n; i++) {
        int32_t nz = (int32_t)noise32(&x->nseed) >> 16;
        b[i] = clamp((b[i] * og + nz * ng) >> 7, -32768, 32767);
    }
}

/* ---------------------------------------------------------------- FILTRE LP (acid) et ses variantes --- */
/* Les variantes d'ACID (réglage ALGO de la page FILT) ; mises au point à l'écoute sur ACID HI (2026-12-15) :
 *   WOW    accent qui s'accumule (le circuit d'accent du TB-303 : un condensateur se charge sur les accents
 *          rapprochés ; analyses du circuit, forums x0xb0x / Devil Fish). Une bosse lissée (~6 ms) ouvre le filtre
 *          sur les accents, d'autant plus que la charge de la piste est pleine (+50 % par accent, -25 % par note).
 *   GROWL  « Filter FM » du Devil Fish : l'onde module la fréquence du 1er filtre à la vitesse audio (+-10 à 20
 *          unités). Approximation (pas dans les références) : coefficients interpolés entre deux jeux par bloc.
 *   VOWEL  un 3e filtre résonant en parallèle (passe-bande, Q ~10), +14 unités (~1 octave), qui bouge deux fois
 *          moins : deux crêtes, comme une voyelle (filtres en parallèle : J. O. Smith, Intro. to Digital Filters).
 *   CRUSH  le filtre ne bouge que par 8 marches et n'est relu que tous les 3 blocs (~2,2 ms) : squelch en escalier.
 * Avec le FILTRE DOUX (après la saturation, passe-bas Butterworth à ~8 kHz, index 113 : enlève le grésillement) :
 *   SING   le filtre résonant est accordé sur le 3e harmonique ; le 2e filtre fait le « piou ». Saturation / 2.
 *   PING   ACID à 50 % + un résonateur (SVF, Q ~400) 2 octaves au-dessus de la note, frappé à chaque note : un
 *          « ting » (J. O. Smith, « resonators »). Crête ~kick x a2 / 4096 : kick réglé pour ~16000.
 *   WAH    l'enveloppe MONTE en 20 blocs (~15 ms) puis redescend 2 fois plus lentement : « ouah ». Saturation / 4.
 *   COMB   une ligne à retard d'une période de la note bouclée sur elle-même (gain 0,9, passe-bas d'un pôle dans la
 *          boucle) : une corde métallique (Karplus-Strong, J. O. Smith, Physical Audio Signal Processing). Retard
 *          fractionnaire, max 255 échantillons : juste au-dessus de ~175 Hz, une octave trop haut en dessous.
 * RATCH (filtre redéclenché 3 fois) a été retirée ; RING est devenue le potard RING du MIX.
 * Avec BP ou HP, ALGO est sans effet (première version : les variantes ont été réglées sur le LP). */
typedef struct {
    tsvf_t c1, c2, chi, c3, cf;
    int32_t kick, dq8, gq4;
    uint32_t algo;
} sfx_lp_t;

static void sfx_lp_block(sfx_lp_t *f, sfx_part_t *pm, sfx_vx_t *x, const voice_t *v, const vmod_t *m,
                         int32_t cutp, int32_t reso, int32_t envamt, int32_t accent, int32_t drive, int32_t fenv,
                         int32_t note16, uint32_t inc)
{
    int32_t fe12 = fenv >> 12, env12 = fe12, amt, cut, k1;
    uint32_t algo = f->algo;

    if (algo == SFX_WAH) {                              /* montée de 20 blocs : l'enveloppe vue est fenv x rampe */
        if (x->va < 20)
            x->va++;
        env12 = (fe12 * x->va) / 20;
    }
    /* accent : la part ACCNT de ENV suit la vélocité, le reste est toujours là (0..127) */
    amt = (envamt * (128 * 127 - accent * (127 - (int32_t)v->vel))) / (127 * 128);
    cut = (cutp << 8) + (((note16 - 60 * 16) * 149) >> 4);   /* suit la note à 50 % (1/16 de demi-ton = 9,3 / 256) */
    if (algo == SFX_CRUSH)                              /* 8 marches */
        cut += ((amt * 96) * ((fenv >> 21) << 9)) >> 12;
    else
        cut += ((amt * 96) * env12) >> 12;              /* + jusqu'à 48 unités (127 x 96 / 256) */
    cut += m->shape - (64 << 8);                        /* SHAPE de l'hôte (LFO, matrice ; 64 << 8 = neutre) */
    k1 = 8192 - reso * 8000 / 127;                      /* k : 2,0 .. 0,047 (Q12) */
    f->gq4 = 16 + drive * 2;                            /* DRIVE : x1 .. x16,9 (Q4) */
    f->kick = 0;

    switch (algo) {
    case SFX_WOW:
        x->va += ((v->vel >= 120 ? fenv : 0) - x->va) >> 3;
        cut += ((x->va >> 12) * (16 * 256 + ((pm->wow * 24 * 256) >> 12))) >> 12;
        cut += (pm->wow * 8 * 256) >> 12;
        break;
    case SFX_GROWL:
        tsvf_coef_k(&f->chi, cut + (10 << 8) + ((10 * 256 * fe12) >> 12), k1);
        break;
    case SFX_VOWEL:
        tsvf_coef_k(&f->c3, cut - (((amt * 96) * fe12) >> 13) + (14 << 8), 400);
        break;
    case SFX_CRUSH:                                     /* la fréquence n'est relue que tous les 3 blocs */
        if (x->va == 0 || x->va >= 3) {
            x->vb = cut;
            x->va = 0;
        }
        x->va++;
        cut = x->vb;
        break;
    case SFX_SING:
        f->gq4 = 16 + drive;
        break;
    case SFX_PING:                                      /* résonateur 2 octaves au-dessus, Q ~400 (k = 10 / 4096) */
        tsvf_coef_k(&f->c3, sfx_cut_of_pitch(note16, 7178), 10);
        if (x->va == 0) {                               /* 1er bloc de la note : la pichenette */
            f->kick = clamp(16000 * 4096 / (f->c3.a2 | 1), 0, 120000);
            x->va = 1;
        }
        break;
    case SFX_WAH:
        f->gq4 = 16 + drive / 2;
        break;
    case SFX_COMB:                                      /* retard = une période : 2^32 / inc échantillons, Q8, */
        f->dq8 = (int32_t)(0xFFFFFFFFu / ((inc >> 8) | 1u)) - 256;   /* - 1 : le retard du passe-bas de la boucle */
        f->dq8 = clamp(f->dq8, 2 << 8, (SFX_COMB_LEN - 2) << 8);
        f->gq4 = 16 + drive;
        break;
    default:
        break;
    }
    if (algo == SFX_GROWL)
        tsvf_coef_k(&f->c1, cut - (10 << 8) - ((10 * 256 * fe12) >> 12), k1);
    else if (algo == SFX_SING)                          /* résonance accordée sur le 3e harmonique */
        tsvf_coef_k(&f->c1, sfx_cut_of_pitch(note16, 5688), k1);
    else
        tsvf_coef_k(&f->c1, cut, k1);
    tsvf_coef_k(&f->c2, cut, 5793);                     /* amortissement 1,41 (Q12) : sans résonance */
    if (algo == SFX_SING || algo == SFX_PING || algo == SFX_WAH || algo == SFX_COMB)
        tsvf_coef_k(&f->cf, 113 << 8, 5793);            /* filtre doux : index 113 = ~8 kHz, Butterworth */
}

/* les deux SVF du LP ; b[] : entrée (MIX), puis sortie avant la saturation (<= 43000) */
static void sfx_lp_run(const sfx_lp_t *f, voice_t *v, sfx_vx_t *x, int32_t *b, uint32_t n)
{
    int32_t a1 = v->s[1], a2 = v->s[2], b1 = v->s[4], b2 = v->s[5], bp;
    uint32_t i;
    switch (f->algo) {
    case SFX_GROWL:                                     /* l'onde choisit le jeu de coefficients (Q12) */
        for (i = 0; i < n; i++) {
            int32_t g = (b[i] + 32768) >> 4, y;
            tsvf_t c = f->c1;
            c.a1 += ((f->chi.a1 - f->c1.a1) * g) >> 12;
            c.a2 += ((f->chi.a2 - f->c1.a2) * g) >> 12;
            c.a3 += ((f->chi.a3 - f->c1.a3) * g) >> 12;
            y = sfx_svf(&c, b[i] >> 3, &a1, &a2, &bp);
            b[i] = tsvf_lp(&f->c2, clamp(y >> 1, -43000, 43000), &b1, &b2);
        }
        break;
    case SFX_VOWEL: {                                   /* + la 2e crête, en parallèle */
        int32_t s1 = x->f3[0], s2 = x->f3[1];
        for (i = 0; i < n; i++) {
            int32_t y = tsvf_lp(&f->c1, b[i] >> 3, &a1, &a2), bp3;
            y = tsvf_lp(&f->c2, clamp(y >> 1, -43000, 43000), &b1, &b2);
            sfx_svf(&f->c3, b[i] >> 3, &s1, &s2, &bp3);
            b[i] = clamp(y + ((bp3 * 3) >> 3), -43000, 43000);
        }
        x->f3[0] = s1;
        x->f3[1] = s2;
        break;
    }
    default:
        for (i = 0; i < n; i++) {
            int32_t y = tsvf_lp(&f->c1, b[i] >> 3, &a1, &a2);
            b[i] = tsvf_lp(&f->c2, clamp(y >> 1, -43000, 43000), &b1, &b2);
        }
        break;
    }
    v->s[1] = a1;
    v->s[2] = a2;
    v->s[4] = b1;
    v->s[5] = b2;
}

/* COMB, après les filtres : y[n] = x + 0,9 x passe-bas(y[n - D]) */
static void sfx_comb_run(const sfx_lp_t *f, sfx_vx_t *x, int32_t *dl, int32_t *b, uint32_t n)
{
    uint32_t w = (uint32_t)x->va & (SFX_COMB_LEN - 1), i;
    int32_t lp = x->vb;
    for (i = 0; i < n; i++) {
        uint32_t r = (w - (uint32_t)(f->dq8 >> 8) + SFX_COMB_LEN) & (SFX_COMB_LEN - 1);
        int32_t d0 = dl[r], d1 = dl[(r - 1u) & (SFX_COMB_LEN - 1)];
        int32_t d = d0 + (((d1 - d0) * (f->dq8 & 255)) >> 8), y;
        lp += (d - lp) >> 1;                            /* la corde s'éteint d'abord dans les aigus */
        y = clamp((b[i] >> 1) + ((lp * 3686) >> 12), -60000, 60000);
        dl[w] = y;
        w = (w + 1u) & (SFX_COMB_LEN - 1);
        b[i] = clamp(y >> 1, -43000, 43000);
    }
    x->va = (int32_t)w;
    x->vb = lp;
}

/* PING : ACID à 50 % + le « ting » du résonateur, après la saturation */
static void sfx_ping_run(const sfx_lp_t *f, sfx_vx_t *x, int32_t *b, uint32_t n)
{
    int32_t s1 = x->f3[0], s2 = x->f3[1], kick = f->kick, pb;
    uint32_t i;
    for (i = 0; i < n; i++) {
        sfx_svf(&f->c3, kick, &s1, &s2, &pb);
        kick = 0;
        b[i] = (b[i] >> 1) + soft_knee(pb, 16000);
    }
    x->f3[0] = s1;
    x->f3[1] = s2;
}

/* le filtre doux, borné avant et après */
static void sfx_soft_run(const sfx_lp_t *f, sfx_vx_t *x, int32_t *b, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        b[i] = clamp(tsvf_lp(&f->cf, clamp(b[i], -32767, 32767), &x->fz[0], &x->fz[1]), -32767, 32767);
}

/* ---------------------------------------------------------------- FILTRE BP (cri) --- */
/* SVF de Simper, sortie passe-bande v1 + 1/4 de passe-bas v2 (calcul de l'ancien mode SCRCH, inchangé). */
static void sfx_bp_run(const tsvf_t *c, voice_t *v, int32_t *b, uint32_t n)
{
    int32_t ic1 = v->s[1], ic2 = v->s[2], v1;
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t v2 = sfx_svf(c, b[i] >> 1, &ic1, &ic2, &v1);
        b[i] = v1 + (v2 >> 2);
    }
    v->s[1] = ic1;
    v->s[2] = ic2;
}

/* ---------------------------------------------------------------- FILTRE HP --- */
/* SVF de Simper, sortie passe-haut v0 - k.v1 - v2 (A. Simper, « Linear Trap Integrated SVF », sorties du SVF).
 * v1 est borné avant le produit : k (Q12, <= 8192) x 150000 < 2^31. */
static void sfx_hp_run(const tsvf_t *c, int32_t k, voice_t *v, int32_t *b, uint32_t n)
{
    int32_t ic1 = v->s[1], ic2 = v->s[2], v1;
    uint32_t i;
    for (i = 0; i < n; i++) {
        int32_t x = b[i] >> 1, v2 = sfx_svf(c, x, &ic1, &ic2, &v1);
        b[i] = clamp(x - v2 - ((k * clamp(v1, -150000, 150000)) >> 12), -200000, 200000);
    }
    v->s[1] = ic1;
    v->s[2] = ic2;
}

/* ---------------------------------------------------------------- DRIVE, RING, ROUGH, sortie --- */
/* saturation : softclip() (tanh tabulée de dsp.c), gain gq4 (Q4) ; shift 1 pour LP (rattrape le / 8 et le / 2
 * de l'entrée), 4 pour BP et HP */
static void sfx_drive_run(int32_t *b, uint32_t n, int32_t gq4, uint32_t shift)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        b[i] = softclip((b[i] * gq4) >> shift);
}

/* RING : le signal multiplié par une sinusoïde à 1,5 x la note (modulation en anneau : J. O. Smith, Spectral
 * Audio Signal Processing, « amplitude modulation ») ; RING 127 = moitié sec, moitié multiplié */
static void sfx_ring_run(sfx_vx_t *x, int32_t *b, uint32_t n, uint32_t inc, int32_t ring)
{
    uint32_t ph = x->rph, rinc = sfx_scale_inc(inc, 6144u), i;
    int32_t g = sfx_gain7(ring);                        /* Q8 : 128 = 1/2 */
    for (i = 0; i < n; i++, ph += rinc) {
        int32_t r = (b[i] * sine_i(ph)) >> 15;
        b[i] += ((r - b[i]) * g) >> 8;
    }
    x->rph = ph;
}

/* ROUGH : tremblement d'amplitude par un LFO à ~70 Hz (calcul de l'ancien mode SCRCH, inchangé).
 * Un cri humain se distingue d'une voix par une modulation rapide d'amplitude entre 30 et 150 Hz (L. H. Arnal et
 * al., « Human screams occupy a privileged niche in the communication soundscape », Current Biology 25, 2015) ;
 * cette référence n'est PAS dans la liste de CLAUDE.md : c'est un choix perceptif, pas une formule DSP. */
static void sfx_rough_run(int32_t *b, uint32_t n, uint32_t *rph, uint32_t rinc, int32_t depth)
{
    uint32_t ph = *rph, i;
    for (i = 0; i < n; i++, ph += rinc) {
        int32_t am = 32767 - ((depth * ((sine_i(ph) + 32767) >> 1)) >> 15);   /* 1 - depth x (0..1) */
        b[i] = (b[i] * am) >> 15;
    }
    *rph = ph;
}

static void sfx_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    sfx_part_t *pm = sfx_sync(t);
    const sfx_patch_t *pa = &pm->pa;
    const int16_t *p = t->p;
    uint32_t vi = sfx_vi(t, v);
    sfx_vx_t *x = &pm->vx[vi];
    int32_t *b = pm->buf;
    int32_t cutp = clamp(p[P_E0], 0, 127), reso = clamp(p[P_E1], 0, 127), envamt = clamp(p[P_E2], 0, 127);
    int32_t decay = clamp(p[P_E3], 0, 127), scoop = clamp(p[P_E4], 0, 127), rough = clamp(p[P_E5], 0, 127);
    int32_t amount = clamp(p[P_E6], 0, 127), speed = clamp(p[P_E7], 0, 127);
    int32_t fenv = v->s[0], penv = v->s[7], semi16, note16, off, ct, jit = 0, depth = 0, fopen = 0, morph = 0;
    const vmod_t *mf = m;                               /* ce que lisent les filtres (m, ou + OPEN) */
    vmod_t mm;
    uint32_t ftype = pa->ftype, inc, rinc = SFX_ROUGH_INC, rph = v->ph[1], i;
    sfx_lp_t lp;

    if (n > CTL)
        n = CTL;

    /* --- une fois par bloc : les enveloppes --- */
    /* enveloppe du filtre : décroissance exponentielle, constante T = 2 + DECAY^2 / 16 blocs (~1,5 ms .. ~0,75 s) ;
     * BP : d'abord une attaque linéaire en 8 blocs (~6 ms : franche mais sans clic) ; WAH : 2 fois plus lente */
    lp.algo = ftype == SFX_LP ? pa->algo : SFX_ACID;
    if (ftype == SFX_BP && v->s[6]) {
        fenv += (1 << 24) / 8;
        if (fenv >= 1 << 24) {
            fenv = 1 << 24;
            v->s[6] = 0;
        }
    } else if (lp.algo == SFX_WAH) {
        fenv -= fenv / (2 * (2 + decay * decay / 16));
    } else {
        fenv -= fenv / (2 + decay * decay / 16);
    }
    penv -= penv >> 5;                                  /* SCOOP : constante 32 blocs ~ 23 ms */

    /* --- la hauteur (1/16 de demi-ton) --- */
    semi16 = (((int32_t)pa->pitch - 64) * 24 / 63) * 16;   /* PITCH : +-24 demi-tons entiers */
    note16 = m->pitch16 + semi16;                       /* la note jouée : le filtre la suit (pas SCOOP ni MOD) */
    ct = ((int32_t)pa->fine - 64) * 50 / 63;            /* FINE : +-50 centièmes */
    off = semi16 - ((scoop * 192 / 127) * (penv >> 12) >> 12);   /* SCOOP : jusqu'à une octave sous la note */
    if (rough) {
        /* vibrato rugueux (courbe en ROUGH^2 : +-0,75 demi-ton à 64, +-3 à 127, suivant le LFO) + un peu de hasard
         * par bloc ; le rythme du LFO bouge aussi (70 Hz +- jusqu'à 25 %) : moins mécanique, plus proche d'une gorge */
        jit = (int32_t)(noise32(&v->s[3]) >> 28) - 8;  /* -8..7 */
        off += ((rough * rough * 3 * (sine_i(rph) >> 3)) >> 22) + ((jit * rough) >> 7);
        rinc = SFX_ROUGH_INC + (uint32_t)(jit * rough * (int32_t)(SFX_ROUGH_INC >> 12));
        /* profondeur du tremblement (Q15) : 0,40 à ROUGH 64, 0,61 à 90, 0,97 à 127 (au-delà de 1, signe inversé) */
        depth = rough * 160 + rough * rough * 7 / 10;
    }
    if (pa->mod_type != SFX_MOD_OFF) {
        int32_t mv;
        if (pa->mod_delay == SFX_DELAY_REL && !v->gate)   /* REL : la touche est lâchée, MOD part maintenant */
            x->mdel = 0;
        mv = sfx_mod(x, pa->mod_type, pa->mod_shape, amount, speed);
        if (pa->mod_type == SFX_MOD_OPEN)
            fopen = mv * 16;                            /* 1/16 de demi-ton -> unités du filtre << 8 (768 -> 48 << 8) */
        else if (pa->mod_type == SFX_MOD_MORPH)
            morph = mv * 20;                            /* 768 -> 15 masques dans SHAPE de l'OSC (1/16 de masque << 6) */
        else
            off += mv;
    }
    if (fopen) {                                        /* OPEN : ajouté à SHAPE, que les trois filtres lisent déjà */
        mm = *m;
        mm.shape += fopen;
        mf = &mm;
    }
    /* rien ne bouge : l'incrément de l'hôte tel quel (le calcul d'ACID) ; sinon, recalculé */
    inc = off == 0 && ct == 0 ? m->inc : cents_inc(clamp(m->pitch16 + off, 0, 2047), ct, m->fine);

    /* --- OSC, MIX --- */
    if (morph) {                                        /* MORPH : seul l'OSC le voit (pas les filtres) */
        vmod_t mo = *m;
        mo.shape += morph;
        sfx_osc(pa, v, x, b, n, inc, &mo, envamt, fenv >> 12);
    } else {
        sfx_osc(pa, v, x, b, n, inc, m, envamt, fenv >> 12);
    }
    if (pa->osc != 127 || pa->noise)
        sfx_mix(pa, x, b, n);

    /* --- FILTRE, DRIVE (et les variantes du LP) --- */
    if (ftype == SFX_LP) {
        sfx_lp_block(&lp, pm, x, v, mf, cutp, reso, envamt, pa->accent, pa->drive, fenv, note16, inc);
        sfx_lp_run(&lp, v, x, b, n);
        if (lp.algo == SFX_COMB)
            sfx_comb_run(&lp, x, pm->comb[vi], b, n);
        sfx_drive_run(b, n, lp.gq4, 1);
        if (lp.algo == SFX_PING)
            sfx_ping_run(&lp, x, b, n);
        if (lp.algo == SFX_SING || lp.algo == SFX_PING || lp.algo == SFX_WAH || lp.algo == SFX_COMB)
            sfx_soft_run(&lp, x, b, n);
    } else {
        int32_t cut = (cutp << 8) + (((note16 - 60 * 16) * 149) >> 4), k;
        tsvf_t c;
        if (ftype == SFX_BP) {
            /* CUT = sommet du cri au do 4 (CUT 93 ~ 3 kHz) ; l'enveloppe monte JUSQU'À CUT puis redescend de ENV,
             * jusqu'à ~36 unités (~2,6 octaves) sous CUT, un peu plus aux vélocités hautes. (Une enveloppe qui pousse
             * AU-DESSUS de CUT envoie la crête vers 10-15 kHz, où la scie n'a presque plus d'énergie : mesuré.) */
            cut -= ((envamt * 72 * (64 + (int32_t)v->vel / 2) >> 7) * (4096 - (fenv >> 12))) >> 12;
            cut += mf->shape - (64 << 8);
            tsvf_coef(&c, cut, reso);                   /* borne la fréquence à 0..127 << 8 */
            sfx_bp_run(&c, v, b, n);
        } else {
            int32_t amt = (envamt * (128 * 127 - pa->accent * (127 - (int32_t)v->vel))) / (127 * 128);
            cut += ((amt * 96) * (fenv >> 12)) >> 12;
            cut += mf->shape - (64 << 8);
            k = 8192 - reso * 7600 / 127;               /* comme tsvf_coef : Q 0,5 .. ~7 */
            tsvf_coef_k(&c, cut, k);
            sfx_hp_run(&c, k, v, b, n);
        }
        sfx_drive_run(b, n, 16 + pa->drive * 2, 4);
    }

    /* --- RING, ROUGH --- */
    if (pa->ring)
        sfx_ring_run(x, b, n, inc, pa->ring);
    if (rough)
        sfx_rough_run(b, n, &rph, rinc, depth);
    else
        rph += rinc * n;                                /* le LFO continue (sans calcul) */

    /* --- sortie --- */
    for (i = 0; i < n; i++)
        out[i] += voice_amp(clamp(b[i], -32767, 32767), m, i);

    v->ph[1] = rph;
    v->s[0] = fenv;
    v->s[7] = penv;
}

/* le hook block : le patch est recopié une fois par bloc, avant les voix */
static void sfx_block(track_t *t) { (void)sfx_sync(t); }

/* ================================================================ les presets --- */
/* Un preset Felucca (EDIT, enveloppe, effets) + son patch SFX, au même rang dans SFX_PATCHES[].
 * EDIT : CUT RESO ENV DECAY SCOOP ROUGH AMNT SPEED. Les anciens modes sont réécrits dans la structure fixe :
 *   CRI et ACID HI doivent sonner à l'octet près comme avant (comparaison des WAV du prototype) ; les autres
 *   peuvent changer un peu (METAL et BELL : plus de feedback FM, indice suivant l'enveloppe du filtre). */
static const preset_t SFX_PRESETS[] = {
    /* FM (ancien METAL) : le filtre LP grand ouvert, l'enveloppe du filtre fait descendre l'indice */
    {"BELL", {127, 0, 127, 127, 0, 0, 0, 64}, {0, 110, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},
    /* METAL retravaillé (tri du 2026-12-21) : une tôle frappée, plus grave (PITCH 52 = -4 demi-tons) et plus longue que BELL ; RING rend les
     * partiels encore moins harmoniques, l'enveloppe du filtre fait baisser l'indice (le son s'éteint en s'assombrissant) */
    {"METAL", {127, 0, 60, 90, 0, 20, 0, 64}, {0, 100, 0, 90}, 0, 0, FX(0, 30, 30, 60), PAT(5)},
    /* BP (ancien SCRCH) : CUT = FILT, ENV = SWEEP */
    /* retravaillé (tri du 2026-12-21) : SEC est un coup très court, 4 demi-tons plus haut (PITCH 76), métallique
     * (RING). Retirés : SCREAM (3e tour : ni la chute ni l'arrivée par en dessous) et BANSHEE (7e tour) */
    {"SHRIEK", {100, 120, 50, 28, 20, 50, 0, 64}, {0, 26, 0, 12}, 0, 0, FX(0, 0, 30, 25), PAT(5)},
    {"STRIDENT", {104, 127, 70, 45, 45, 90, 0, 64}, {0, 34, 0, 16}, 0, 0, FX(0, 0, 25, 30), PAT(5)},
    {"SEC", {100, 110, 60, 10, 20, 40, 0, 64}, {0, 10, 0, 4}, 0, 0, FX(0, 0, 15, 0), PAT(5)},
    {"CRI", {90, 110, 90, 75, 95, 127, 0, 64}, {0, 40, 70, 45}, 0, 0, FX(0, 0, 25, 30), PAT(5)},   /* tenu : SUS 70 */
    /* LP (ancien ACID) */
    {"ACID", {70, 120, 90, 40, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},
    {"ACID SQR", {74, 122, 100, 35, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},
    {"ACID HI", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    /* les variantes : les réglages d'ACID HI, seul ALGO change (RING : le potard RING du MIX). VOWEL, CRUSH, PING et WAH
     * ont été retravaillés (tri du 2026-12-21 : « il ressemble à tous les autres ») : chacun a ses propres réglages,
     * choisis pour faire entendre sa variante (filtre lent pour VOWEL, CRUSH et WAH ; corps grave pour PING) */
    {"WOW", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"GROWL", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"VOWEL", {60, 110, 100, 80, 0, 0, 0, 64}, {0, 60, 80, 30}, 0, 0, FX(0, 0, 30, 30), PAT(5)},
    {"RING", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"CRUSH", {70, 120, 127, 90, 0, 40, 0, 64}, {0, 60, 80, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"SING", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"PING", {40, 60, 40, 20, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},
    {"WAH", {50, 100, 127, 100, 0, 0, 0, 64}, {0, 60, 70, 20}, 0, 0, FX(0, 0, 30, 30), PAT(5)},
    {"COMB", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    /* nouveaux : un exemple par étage ajouté (MOD, bruit, HP), à écouter et régler */
    {"LASER", {100, 70, 40, 30, 0, 0, 127, 100}, {0, 40, 0, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},
    {"SIREN", {110, 50, 0, 64, 0, 0, 32, 70}, {10, 60, 110, 40}, 0, 0, FX(0, 0, 25, 40), PAT(5)},
    {"BLIPS", {70, 60, 60, 30, 0, 0, 64, 105}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},
    {"RISER", {60, 90, 0, 64, 0, 0, 100, 20}, {20, 60, 120, 60}, 0, 0, FX(0, 0, 30, 60), PAT(5)},
    {"HISS", {96, 100, 60, 20, 0, 60, 0, 64}, {0, 30, 0, 15}, 0, 0, FX(0, 0, 25, 30), PAT(5)},
    /* demandés le 2026-12-21 : « strident, notes répétées vite, une tonalité criarde tenue, puis quelques secondes
     * après un sweep rapide vers plus aigu ». Partis de WAH (aimé), une octave plus haut (PITCH 96 = +12), MONO.
     * La répétition rapide = le SLICER de la piste (GATE, motif 1 x.x.x..., 1/32 : synchro sur le tempo), pas le
     * moteur. DELAY 76 (~1,4 s) puis un sweep en ~0,13 s (SPEED 100), courbe brusque (SHAPE 100) :
     *   WAH UP    la NOTE monte d'une octave (MOD RISE, AMNT 32 = 12 demi-tons)
     *   WAH OPEN  le FILTRE s'ouvre (MOD OPEN, AMNT 127 = +48 unités, ~3,5 octaves), la note reste ; CUT 45 :
     *             plus sombre au départ, pour que l'ouverture s'entende */
    {"WAH UP", {70, 105, 127, 100, 0, 0, 32, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},
    {"WAH OPEN", {45, 110, 127, 100, 0, 0, 127, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},
    /* précisé le 2026-12-21 : « la note tient tant que la touche est enfoncée, et quand on lâche, le sweep rapide ».
     * Comme WAH UP / WAH OPEN, mais DELAY = REL : le sweep part au lâcher, pendant le relâchement du volume
     * (REL 50 : constante ~0,23 s, assez pour entendre le sweep). Essayés d'abord avec le SLICER, puis sans. */
    /* Validés au 6e tour (2026-12-21) : SANS découpage (le SLICER faisait « trop de vibration »), et un sweep bien
     * plus rapide au lâcher : SPEED 112 = ~40 ms, 120 = ~10 ms (mesuré : l'octave est atteinte en ~35 et ~25 ms).
     *   REL UP   la base WAH (onde carrée, « ouah », filtre doux) : le plus rond
     *   REL CRI  les réglages d'ACID HI (scie, résonance à fond, pleine saturation) : strident, ~3 x plus brillant
     *   REL ZAP  REL CRI avec un sweep presque instantané
     * REL OPEN (le filtre s'ouvre au lâcher, la note reste) : gardé au 7e tour, avec le SLICER de la piste complet
     * (DEPTH 100 %) ou léger (DEPTH 40 %) ; sans découpage, il a été retiré. */
    {"REL UP", {70, 105, 127, 100, 0, 0, 32, 112}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},
    {"REL CRI", {90, 127, 70, 25, 0, 0, 32, 112}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},
    {"REL ZAP", {90, 127, 70, 25, 0, 0, 32, 120}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},
    {"REL OPEN", {45, 110, 127, 100, 0, 0, 127, 100}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},
    /* MASK (synthèse bitmask, essais du 2026-12-21) : RATIO = masque de départ, INDEX = balayage par l'enveloppe.
     * 2e tour : « doux, flûte / orgue, un son qui évolue » (référence : démo Kodamo du MASK1, mode Slurred).
     * Masques doux (0 à 5), filtre ouvert sans résonance, saturation à peine (DRIVE 6 : remet le niveau), attaque lente ; MOD MORPH fait aller et
     * venir le masque tant que la note est tenue. */
    /* BITS, 4e tour : « un peu trop aigu et criard » -> plus d'octave en plus (PITCH 64), banque DOUCE (masques 17 à
     * ~21 au lieu du demi-sinus 2 à 5), filtre plus sombre (CUT 85), un peu moins de souffle */
    {"BITS", {85, 0, 0, 40, 0, 0, 40, 30}, {30, 60, 100, 50}, 0, 0, FX(0, 0, 35, 40), PAT(5)},       /* flûte */
    {"SCAN", {110, 0, 0, 40, 0, 0, 50, 18}, {12, 60, 110, 55}, 0, 0, FX(0, 0, 35, 40), PAT(5)},      /* orgue */
    /* 3e tour (d'après la démo Kodamo, mesurée : énergie sous ~700 Hz, harmoniques h2 ~-15 dB, h3 ~-20 dB, accords
     * dans le médium-grave) : banque DOUCE, une octave plus bas (PITCH 32 = -12), filtre LP sombre sans résonance
     * (CUT ~68 : ~600 Hz au do 3). DRIFT : le va-et-vient reste dans 4 masques voisins (plus de saut d'octave).
     * VELVET : le plus proche de la démo, masque 19 à peine plus brillant à l'attaque (INDEX), sans mouvement. */
    {"DRIFT", {72, 0, 0, 40, 0, 0, 34, 14}, {30, 80, 110, 60}, 0, 0, FX(0, 0, 40, 50), PAT(5)},     /* nappe */
    {"VELVET", {68, 0, 90, 60, 0, 0, 0, 64}, {4, 70, 100, 45}, 0, 0, FX(0, 0, 40, 40), PAT(5)},     /* doux */
    {"SHARDS", {127, 0, 0, 40, 0, 0, 0, 64}, {0, 25, 0, 10}, 0, 0, FX(0, 0, 30, 30), PAT(5)},        /* éclats */
    /* ---- presets générés (proto/sfx_gen.c) puis triés à l'écoute le 2026-12-21 : début ---- */
    /* générés : A. FM / métal */
    {"GONG", {127, 0, 104, 127, 0, 0, 0, 64}, {0, 73, 0, 85}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"ANVIL", {127, 0, 60, 90, 0, 20, 0, 64}, {0, 100, 0, 90}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    {"CLANG", {127, 0, 127, 127, 0, 0, 0, 64}, {0, 101, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"TINK", {127, 0, 60, 104, 0, 35, 0, 64}, {0, 100, 0, 76}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    {"CHIME", {127, 0, 127, 127, 0, 0, 0, 64}, {0, 122, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"RIVET", {127, 0, 127, 127, 0, 10, 0, 64}, {0, 110, 0, 85}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"BOLT", {127, 0, 127, 127, 0, 15, 0, 64}, {0, 41, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"STEEL", {127, 0, 127, 125, 0, 1, 0, 64}, {0, 98, 0, 86}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"CHROME", {127, 0, 83, 90, 0, 20, 0, 64}, {0, 100, 0, 37}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    {"IRON", {127, 0, 127, 127, 0, 0, 0, 64}, {0, 98, 0, 42}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"BRASS", {127, 0, 113, 127, 0, 0, 0, 64}, {0, 127, 0, 31}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"ZINC", {127, 0, 96, 127, 0, 0, 0, 64}, {0, 120, 0, 38}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"COBALT", {127, 0, 110, 110, 0, 10, 0, 64}, {0, 110, 0, 80}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL ; retravaillé : grave, inharmonique (trop proche de ZINC) */
    {"TITAN", {127, 0, 90, 100, 0, 25, 0, 64}, {0, 100, 0, 90}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL ; retravaillé : lourd et saturé, rapport 4, une quinte plus bas */
    {"NICKEL", {127, 0, 114, 127, 0, 3, 0, 64}, {0, 96, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"FORGE", {127, 0, 60, 90, 0, 23, 0, 64}, {0, 51, 0, 51}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    {"HAMMER", {127, 0, 80, 66, 0, 20, 0, 64}, {0, 55, 0, 37}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    {"SPRING", {127, 0, 60, 90, 0, 23, 0, 64}, {0, 100, 0, 53}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    {"PIPE", {127, 0, 127, 127, 0, 10, 0, 64}, {0, 102, 0, 42}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"TUBE", {127, 0, 127, 68, 0, 15, 0, 64}, {0, 72, 0, 105}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL */
    {"CYMBAL", {85, 40, 0, 110, 0, 0, 0, 64}, {0, 110, 0, 90}, 0, 0, FX(0, 0, 25, 70), PAT(3)},  /* de BELL ; retravaillé : FM inharmonique (1.41) deux octaves plus haut, indice à fond, souffle, RING, filtre HP */
    {"BLADE", {127, 0, 54, 90, 0, 20, 0, 64}, {0, 41, 0, 90}, 0, 0, FX(0, 30, 30, 60), PAT(5)},  /* de METAL */
    /* générés : B. Cris */
    {"HOWL", {95, 110, 90, 75, 95, 127, 0, 64}, {0, 48, 70, 5}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de CRI */
    {"YELP", {109, 127, 70, 34, 45, 90, 0, 64}, {0, 49, 0, 19}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"SQUEAL", {100, 110, 60, 10, 12, 40, 0, 64}, {0, 26, 0, 31}, 0, 0, FX(0, 0, 15, 0), PAT(5)},  /* de SEC */
    {"SCREECH", {95, 110, 56, 28, 4, 73, 0, 64}, {0, 26, 0, 14}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK */
    {"CROW", {100, 110, 75, 65, 20, 40, 0, 64}, {0, 10, 0, 58}, 0, 0, FX(0, 0, 15, 0), PAT(5)},  /* de SEC */
    {"HAWK", {102, 111, 53, 27, 58, 50, 0, 64}, {0, 17, 0, 59}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK */
    {"GULL", {109, 121, 47, 45, 24, 90, 0, 64}, {0, 34, 0, 19}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"RAZOR", {105, 125, 70, 18, 60, 100, 32, 105}, {0, 25, 0, 10}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK ; retravaillé : une quinte plus haut, ROUGH, RING, et une chute d'une octave (MOD DROP) : trop proche de SCREECH */
    {"SHRILL", {104, 123, 70, 45, 45, 90, 0, 64}, {0, 25, 0, 23}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"KEEN", {104, 127, 53, 45, 45, 90, 0, 64}, {0, 44, 0, 18}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"PIERCE", {108, 120, 50, 28, 20, 70, 0, 64}, {0, 15, 0, 13}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK */
    {"NEEDLE", {99, 127, 70, 14, 45, 85, 0, 64}, {0, 57, 0, 16}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"SPIKE", {90, 110, 90, 75, 95, 76, 0, 64}, {0, 40, 70, 45}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de CRI */
    {"FANG", {100, 110, 50, 40, 20, 50, 0, 64}, {0, 18, 0, 22}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK */
    {"CLAW", {99, 120, 38, 67, 41, 60, 0, 64}, {0, 41, 0, 49}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK */
    {"HARPY", {107, 113, 60, 9, 21, 37, 0, 64}, {0, 16, 0, 34}, 0, 0, FX(0, 0, 15, 0), PAT(5)},  /* de SEC */
    {"GHOUL", {104, 127, 100, 45, 73, 90, 0, 64}, {0, 25, 0, 60}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"GARGLE", {94, 113, 90, 75, 95, 127, 0, 64}, {0, 40, 70, 27}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de CRI */
    {"THROAT", {104, 127, 55, 45, 45, 35, 0, 64}, {0, 15, 0, 16}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de STRIDENT */
    {"LUNGS", {90, 110, 93, 32, 95, 127, 0, 64}, {0, 23, 70, 35}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de CRI */
    {"SHOUT", {90, 110, 96, 75, 20, 25, 0, 64}, {0, 40, 70, 21}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de CRI */
    {"VOX", {100, 113, 50, 16, 20, 33, 0, 64}, {0, 18, 0, 20}, 0, 0, FX(0, 0, 30, 25), PAT(5)},  /* de SHRIEK */
    /* générés : C. Acid */
    {"SQUELCH", {68, 120, 92, 40, 0, 37, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"BUBBLE", {63, 122, 102, 35, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID SQR */
    {"SLIME", {74, 127, 100, 35, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID SQR */
    {"TOXIN", {60, 95, 71, 35, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID SQR */
    {"VENOM", {47, 127, 90, 40, 0, 7, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"BILE", {74, 122, 110, 35, 0, 11, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID SQR */
    {"CAUSTIC", {33, 127, 70, 23, 51, 19, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de ACID HI */
    {"CORRODE", {55, 118, 95, 45, 0, 50, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de ACID HI ; retravaillé : sans SCOOP ni RING (« sonne mal »), carré grave, souffle, ROUGH */
    {"ETCH", {108, 120, 85, 32, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"LEMON", {43, 111, 90, 26, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"VINEGAR", {32, 75, 55, 35, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID SQR */
    {"BLEACH", {48, 115, 90, 40, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"HYDRA", {63, 120, 98, 40, 46, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"LIQUID", {90, 120, 42, 81, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de ACID HI */
    {"GOO", {51, 120, 90, 29, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    {"OOZE", {33, 116, 105, 47, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID SQR */
    {"FIZZ", {60, 120, 100, 30, 0, 0, 12, 110}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de ACID HI ; retravaillé : une octave plus haut, filtre moins fermé, enveloppe plus courte, bulles (bruit, MOD RAND rapide sur 4 demi-tons) */
    {"NEON", {33, 127, 70, 25, 18, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de ACID HI */
    {"LYSERG", {51, 87, 33, 24, 0, 0, 0, 64}, {0, 40, 90, 6}, 0, 0, FX(0, 0, 25, 20), PAT(5)},  /* de ACID */
    /* générés : D. Variantes d'ACID */
    {"QUACK", {50, 91, 114, 43, 0, 0, 0, 64}, {0, 60, 70, 20}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de WAH */
    {"WOBBLE", {40, 60, 52, 97, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    {"YAWN", {90, 127, 67, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de SING */
    {"MOUTH", {50, 100, 127, 100, 0, 0, 0, 64}, {0, 60, 70, 20}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de WAH */
    {"TALK", {60, 110, 105, 33, 0, 0, 0, 64}, {0, 60, 80, 30}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de VOWEL */
    {"GRIND", {65, 114, 110, 55, 0, 20, 0, 64}, {0, 60, 80, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de CRUSH ; retravaillé : une octave plus bas, moins de bruit et de saturation */
    {"CHEW", {46, 89, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de SING */
    {"PLINK", {50, 110, 100, 80, 0, 0, 0, 64}, {0, 60, 50, 20}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de VOWEL ; retravaillé : SUSTAIN 50, RELEASE 20 (un peu plus court) */
    {"TING", {60, 113, 94, 32, 0, 0, 0, 64}, {0, 60, 80, 30}, 0, 0, FX(0, 0, 30, 10), PAT(5)},  /* de VOWEL ; retravaillé : moins de réverbe (30 -> 10) */
    {"PLUCK", {40, 64, 48, 19, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    {"HARP", {90, 127, 70, 25, 0, 0, 0, 64}, {0, 30, 80, 5}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de SING */
    {"STRING", {70, 60, 127, 23, 0, 40, 0, 64}, {0, 60, 80, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de CRUSH */
    {"CHOIR", {94, 60, 40, 20, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    {"CHANT", {83, 90, 98, 80, 0, 0, 0, 64}, {0, 60, 80, 30}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de VOWEL */
    {"DUCK", {67, 60, 46, 20, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    {"FROG", {40, 71, 40, 27, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    {"BURP", {40, 60, 40, 20, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    {"GULP", {50, 111, 120, 70, 0, 0, 0, 64}, {0, 60, 70, 20}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de WAH */
    {"MUNCH", {50, 100, 48, 100, 0, 0, 0, 64}, {0, 60, 70, 20}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de WAH */
    {"SPIT", {40, 60, 40, 59, 0, 0, 0, 64}, {0, 30, 0, 10}, 0, 0, FX(0, 0, 50, 30), PAT(5)},  /* de PING */
    /* générés : E. FX de hauteur */
    {"ZAP", {120, 50, 0, 64, 0, 0, 57, 84}, {10, 60, 110, 40}, 0, 0, FX(0, 0, 25, 40), PAT(5)},  /* de SIREN */
    {"PEW", {68, 37, 0, 64, 0, 0, 32, 73}, {10, 60, 110, 40}, 0, 0, FX(0, 0, 25, 40), PAT(5)},  /* de SIREN */
    {"PIOU", {50, 77, 40, 30, 0, 0, 127, 100}, {0, 40, 0, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de LASER */
    {"BLASTER", {70, 69, 60, 30, 0, 0, 64, 120}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"PHASER", {105, 49, 40, 30, 0, 0, 127, 125}, {0, 40, 0, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de LASER */
    {"UFO", {69, 31, 60, 30, 0, 0, 64, 95}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"SONAR", {79, 60, 60, 30, 0, 0, 84, 108}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"ALARM", {112, 58, 0, 64, 0, 0, 114, 45}, {10, 60, 110, 40}, 0, 0, FX(0, 0, 25, 40), PAT(5)},  /* de SIREN */
    {"BEEP", {103, 70, 40, 30, 0, 0, 127, 92}, {0, 40, 0, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de LASER */
    {"BLEEP", {100, 35, 0, 64, 0, 0, 32, 60}, {10, 60, 110, 40}, 0, 0, FX(0, 0, 25, 40), PAT(5)},  /* de SIREN */
    {"CHIRP", {100, 70, 40, 30, 0, 0, 115, 84}, {0, 40, 0, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de LASER */
    {"TWEET", {70, 60, 60, 30, 0, 0, 109, 105}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"DROID", {112, 50, 0, 64, 0, 0, 48, 90}, {10, 60, 110, 40}, 0, 0, FX(0, 0, 25, 40), PAT(5)},  /* de SIREN */
    {"ROBOT", {70, 49, 60, 30, 0, 0, 64, 100}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"WARP", {70, 60, 60, 30, 0, 0, 64, 87}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"BOING", {102, 50, 40, 30, 0, 0, 127, 94}, {0, 40, 0, 20}, 0, 0, FX(0, 0, 30, 20), PAT(5)},  /* de LASER ; retravaillé : chute un peu plus lente (SPEED 100 -> 94, ~135 -> ~200 ms) */
    {"ZIP", {70, 67, 60, 30, 0, 0, 64, 105}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"ZOOM", {70, 60, 60, 30, 0, 0, 64, 113}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"ROCKET", {70, 60, 60, 30, 0, 0, 64, 100}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    {"METEOR", {70, 60, 60, 30, 0, 0, 64, 105}, {0, 40, 110, 20}, 0, 0, FX(0, 0, 35, 25), PAT(5)},  /* de BLIPS */
    /* générés : F. Bruit */
    {"STEAM", {110, 113, 60, 20, 0, 60, 0, 64}, {0, 46, 24, 15}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"WIND", {80, 90, 0, 20, 0, 0, 50, 20}, {70, 53, 110, 80}, 0, 0, FX(0, 0, 25, 40), PAT(5)},  /* de HISS ; retravaillé : « plus venteux, lisse » : LP résonant, sans ROUGH, attaque et relâchement lents, le filtre monte en ~2 s (OPEN) */
    {"STORM", {96, 100, 52, 20, 0, 82, 0, 64}, {0, 88, 0, 12}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"RAIN", {96, 100, 59, 12, 0, 60, 0, 64}, {0, 30, 1, 15}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"SURF", {96, 107, 60, 20, 0, 57, 0, 64}, {0, 50, 0, 15}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"SPRAY", {115, 30, 60, 15, 0, 0, 0, 64}, {0, 60, 0, 20}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS ; retravaillé : filtre BP haut et peu résonant, sans ROUGH (trop proche de SURF) */
    {"SAND", {96, 109, 60, 24, 0, 60, 0, 64}, {0, 30, 6, 36}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"DUST", {91, 100, 60, 13, 0, 60, 0, 64}, {0, 64, 0, 23}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"ASH", {98, 100, 60, 34, 0, 76, 0, 64}, {0, 90, 0, 51}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"STATIC", {96, 100, 60, 20, 0, 60, 0, 64}, {0, 30, 18, 15}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"RADIO", {90, 109, 60, 20, 0, 54, 0, 64}, {0, 43, 0, 29}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"VINYL", {81, 46, 85, 20, 0, 60, 0, 64}, {0, 14, 0, 15}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"BREATH", {96, 93, 60, 20, 0, 60, 0, 64}, {0, 53, 0, 17}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS */
    {"SHAKER", {82, 60, 60, 20, 0, 0, 0, 64}, {0, 20, 0, 10}, 0, 0, FX(0, 0, 25, 30), PAT(5)},  /* de HISS ; retravaillé : très court, filtre HP, sans ROUGH (identique à BREATH) */
    /* générés : G. Sweeps */
    {"LIFT", {51, 110, 127, 100, 0, 0, 48, 103}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL OPEN */
    {"CLIMB", {70, 105, 127, 100, 0, 0, 47, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de WAH UP */
    {"SOAR", {90, 127, 70, 25, 0, 0, 31, 120}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL ZAP */
    {"SURGE", {40, 110, 127, 100, 0, 0, 127, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de WAH OPEN */
    {"RUSH", {51, 127, 70, 25, 0, 0, 32, 121}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL ZAP */
    {"FLARE", {40, 110, 127, 100, 0, 0, 48, 92}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL OPEN */
    {"BURST", {45, 110, 127, 100, 0, 0, 48, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de WAH OPEN */
    {"LAUNCH", {61, 105, 127, 100, 0, 0, 33, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de WAH UP */
    {"UPLIFT", {69, 127, 70, 25, 0, 0, 32, 112}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL CRI */
    {"ASCEND", {43, 127, 70, 25, 0, 0, 31, 115}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL ZAP */
    {"TAKEOFF", {68, 127, 70, 25, 0, 0, 39, 121}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL ZAP */
    {"SPRINT", {40, 110, 127, 100, 0, 0, 127, 100}, {0, 60, 90, 10}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de WAH OPEN */
    {"ESCAPE", {46, 127, 70, 25, 0, 0, 32, 97}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL CRI */
    {"FLEE", {67, 127, 70, 25, 0, 0, 30, 105}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL CRI */
    {"JUMP", {40, 105, 127, 100, 0, 0, 17, 112}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL UP */
    {"LEAP", {40, 110, 127, 100, 0, 0, 48, 100}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL OPEN */
    {"VAULT", {73, 127, 70, 25, 0, 0, 37, 109}, {0, 60, 90, 50}, 0, 1, FX(0, 0, 30, 25), PAT(5)},  /* de REL ZAP */
    /* générés : H. Bitmask */
    {"PIXEL", {93, 0, 0, 40, 0, 0, 38, 7}, {12, 60, 110, 55}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de SCAN */
    {"BYTE", {127, 0, 0, 40, 0, 0, 10, 45}, {0, 25, 0, 10}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"NIBBLE", {127, 0, 19, 40, 0, 0, 10, 45}, {0, 25, 0, 10}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"CHIP", {125, 0, 0, 40, 0, 0, 10, 45}, {0, 25, 0, 73}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"MOSAIC", {104, 0, 0, 40, 0, 0, 37, 18}, {12, 60, 110, 36}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de SCAN */
    {"GRID", {68, 0, 98, 60, 0, 0, 10, 45}, {3, 70, 100, 45}, 0, 0, FX(0, 0, 40, 40), PAT(5)},  /* de VELVET */
    {"PRISM", {90, 0, 0, 40, 0, 0, 50, 37}, {12, 60, 110, 55}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de SCAN */
    {"CRYSTAL", {120, 0, 0, 40, 0, 0, 34, 12}, {20, 80, 110, 71}, 0, 0, FX(0, 0, 40, 50), PAT(5)},  /* de DRIFT */
    {"GLASS", {60, 0, 90, 60, 0, 0, 14, 10}, {4, 70, 100, 54}, 0, 0, FX(0, 0, 40, 40), PAT(5)},  /* de VELVET */
    {"FROST", {80, 0, 0, 40, 0, 0, 50, 29}, {21, 60, 100, 14}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de BITS */
    {"ICE", {89, 0, 90, 60, 0, 0, 10, 45}, {4, 70, 100, 35}, 0, 0, FX(0, 0, 40, 40), PAT(5)},  /* de VELVET */
    {"MIST", {68, 0, 90, 60, 0, 0, 10, 45}, {4, 70, 100, 31}, 0, 0, FX(0, 0, 40, 40), PAT(5)},  /* de VELVET */
    {"HAZE", {68, 0, 38, 60, 0, 0, 26, 15}, {5, 70, 100, 45}, 0, 0, FX(0, 0, 40, 40), PAT(5)},  /* de VELVET */
    {"HALO", {122, 0, 0, 40, 0, 0, 61, 33}, {39, 60, 110, 55}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de SCAN */
    {"AURA", {68, 0, 0, 40, 0, 0, 10, 45}, {10, 25, 0, 42}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"DREAM", {90, 0, 0, 40, 0, 0, 10, 45}, {32, 25, 0, 10}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"CLOUD", {61, 0, 90, 60, 0, 0, 10, 45}, {5, 70, 100, 28}, 0, 0, FX(0, 0, 40, 40), PAT(5)},  /* de VELVET */
    {"SILK", {93, 0, 85, 40, 0, 0, 35, 14}, {30, 80, 110, 60}, 0, 0, FX(0, 0, 40, 50), PAT(5)},  /* de DRIFT */
    {"SATIN", {110, 0, 33, 40, 0, 0, 61, 14}, {7, 60, 110, 55}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de SCAN */
    {"FLUTE", {112, 0, 0, 40, 0, 0, 13, 45}, {8, 25, 0, 31}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"ORGAN", {76, 0, 0, 40, 0, 0, 62, 45}, {9, 25, 0, 10}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"REED", {110, 0, 0, 40, 0, 0, 63, 19}, {6, 60, 110, 55}, 0, 0, FX(0, 0, 35, 40), PAT(5)},  /* de SCAN */
    {"OBOE", {65, 0, 84, 40, 0, 0, 34, 14}, {31, 80, 110, 34}, 0, 0, FX(0, 0, 40, 50), PAT(5)},  /* de DRIFT */
    {"CELESTE", {120, 0, 0, 40, 0, 0, 10, 45}, {31, 25, 0, 79}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    {"TEMPLE", {91, 0, 32, 40, 0, 0, 46, 45}, {0, 25, 0, 62}, 0, 0, FX(0, 0, 30, 30), PAT(5)},  /* de SHARDS */
    /* ---- presets générés : fin ---- */
};

/*                  wave       PITCH FINE RATIO IDX  MOD            SHAPE OSC NOISE RING FILT    ACCNT ALGO       DRIVE TAG */
static const sfx_patch_t SFX_PATCHES[] = {
    SFX_PATCH(SFX_FM, 64, 64, 6, 78, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL),    /* BELL */
    SFX_PATCH(SFX_FM, 52, 64, 15, 110, SFX_MOD_OFF, 64, 127, 0, 70, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL), /* METAL */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 110, SFX_TAG_CRI),    /* SHRIEK */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI),     /* STRIDENT */
    SFX_PATCH(SFX_SAW, 76, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 40, SFX_BP, 64, SFX_ACID, 110, SFX_TAG_CRI),   /* SEC */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI),     /* CRI */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 80, SFX_ACID, 60, SFX_TAG_ACID),    /* ACID */
    SFX_PATCH(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 80, SFX_ACID, 90, SFX_TAG_ACID),    /* ACID SQR */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_ACID),   /* ACID HI */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_WOW, 110, SFX_TAG_ACID),    /* WOW */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_GROWL, 110, SFX_TAG_ACID),  /* GROWL */
    SFX_PATCH(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 100, SFX_VOWEL, 80, SFX_TAG_ACID),  /* VOWEL */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 127, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_ACID), /* RING */
    SFX_PATCH(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 30, 0, SFX_LP, 90, SFX_CRUSH, 127, SFX_TAG_ACID), /* CRUSH */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_SING, 110, SFX_TAG_ACID),   /* SING */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 60, SFX_TAG_ACID),    /* PING */
    SFX_PATCH(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_ACID),    /* WAH */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_COMB, 110, SFX_TAG_ACID),   /* COMB */
    SFX_PATCH(SFX_SQR, 64, 64, 1, 64, SFX_MOD_DROP, 20, 127, 0, 0, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_FX),     /* LASER */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_SIREN, 0, 127, 0, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX),     /* SIREN */
    SFX_PATCH(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RAND, 127, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX),    /* BLIPS */
    SFX_PATCH(SFX_SAW, 64, 64, 1, 64, SFX_MOD_RISE, 64, 90, 127, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX),    /* RISER */
    SFX_PATCH(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 50, SFX_TAG_NOISE), /* HISS */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 76), /* WAH UP */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OPEN, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 76), /* WAH OPEN */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX,
                 SFX_DELAY_REL),                                                                                /* REL UP */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX,
                 SFX_DELAY_REL),                                                                                /* REL CRI */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX,
                 SFX_DELAY_REL),                                                                                /* REL ZAP */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OPEN, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX,
                 SFX_DELAY_REL),                                                                                /* REL OPEN */
    SFX_PATCH(SFX_MASK, 64, 64, 17, 0, SFX_MOD_MORPH, 0, 120, 10, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX),      /* BITS */
    SFX_PATCH(SFX_MASK, 64, 64, 0, 0, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX),        /* SCAN */
    SFX_PATCH(SFX_MASK, 32, 64, 18, 0, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 0, SFX_ACID, 6, SFX_TAG_FX),       /* DRIFT */
    SFX_PATCH(SFX_MASK, 32, 64, 19, 40, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX),       /* VELVET */
    SFX_PATCH(SFX_MASK, 88, 64, 15, 0, SFX_MOD_OFF, 64, 127, 0, 50, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL),  /* SHARDS */
    /* ---- presets générés (proto/sfx_gen.c) puis triés à l'écoute le 2026-12-21 : début ---- */
    /* générés : A. FM / métal */
    SFX_PATCH_DL(SFX_FM, 96, 64, 3, 78, SFX_MOD_OFF, 64, 127, 0, 32, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* GONG */
    SFX_PATCH_DL(SFX_FM, 52, 64, 11, 110, SFX_MOD_OFF, 64, 127, 0, 57, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL, 0),  /* ANVIL */
    SFX_PATCH_DL(SFX_FM, 64, 64, 15, 78, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 15, SFX_TAG_METAL, 0),  /* CLANG */
    SFX_PATCH_DL(SFX_FM, 96, 64, 12, 110, SFX_MOD_OFF, 64, 127, 0, 43, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL, 0),  /* TINK */
    SFX_PATCH_DL(SFX_FM, 96, 64, 6, 68, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 0, SFX_TAG_METAL, 0),  /* CHIME */
    SFX_PATCH_DL(SFX_FM, 64, 64, 13, 78, SFX_MOD_OFF, 64, 127, 0, 20, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* RIVET */
    SFX_PATCH_DL(SFX_FM, 64, 64, 6, 73, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* BOLT */
    SFX_PATCH_DL(SFX_FM, 96, 64, 11, 87, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* STEEL */
    SFX_PATCH_DL(SFX_FM, 52, 64, 5, 110, SFX_MOD_OFF, 64, 127, 0, 70, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL, 0),  /* CHROME */
    SFX_PATCH_DL(SFX_FM, 83, 64, 0, 89, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 55, SFX_TAG_METAL, 0),  /* IRON */
    SFX_PATCH_DL(SFX_FM, 64, 64, 2, 57, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* BRASS */
    SFX_PATCH_DL(SFX_FM, 64, 64, 6, 59, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* ZINC */
    SFX_PATCH_DL(SFX_FM, 32, 64, 10, 90, SFX_MOD_OFF, 64, 127, 0, 40, SFX_LP, 60, SFX_ACID, 30, SFX_TAG_METAL, 0),  /* COBALT */
    SFX_PATCH_DL(SFX_FM, 45, 64, 7, 80, SFX_MOD_OFF, 64, 127, 0, 30, SFX_LP, 60, SFX_ACID, 90, SFX_TAG_METAL, 0),  /* TITAN */
    SFX_PATCH_DL(SFX_FM, 64, 64, 0, 78, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 6, SFX_TAG_METAL, 0),  /* NICKEL */
    SFX_PATCH_DL(SFX_FM, 64, 64, 15, 66, SFX_MOD_OFF, 64, 127, 0, 61, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL, 0),  /* FORGE */
    SFX_PATCH_DL(SFX_FM, 83, 64, 1, 113, SFX_MOD_OFF, 64, 127, 0, 70, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL, 0),  /* HAMMER */
    SFX_PATCH_DL(SFX_FM, 52, 64, 0, 110, SFX_MOD_OFF, 64, 127, 0, 70, SFX_LP, 30, SFX_ACID, 60, SFX_TAG_METAL, 0),  /* SPRING */
    SFX_PATCH_DL(SFX_FM, 64, 64, 13, 78, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 24, SFX_TAG_METAL, 0),  /* PIPE */
    SFX_PATCH_DL(SFX_FM, 83, 64, 14, 83, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 60, SFX_ACID, 8, SFX_TAG_METAL, 0),  /* TUBE */
    SFX_PATCH_DL(SFX_FM, 127, 64, 15, 127, SFX_MOD_OFF, 64, 127, 50, 90, SFX_HP, 60, SFX_ACID, 30, SFX_TAG_METAL, 0),  /* CYMBAL */
    SFX_PATCH_DL(SFX_FM, 52, 64, 9, 110, SFX_MOD_OFF, 64, 127, 0, 51, SFX_LP, 30, SFX_ACID, 54, SFX_TAG_METAL, 0),  /* BLADE */
    /* générés : B. Cris */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* HOWL */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* YELP */
    SFX_PATCH_DL(SFX_SAW, 76, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 40, SFX_BP, 64, SFX_ACID, 65, SFX_TAG_CRI, 0),  /* SQUEAL */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 110, SFX_TAG_CRI, 0),  /* SCREECH */
    SFX_PATCH_DL(SFX_SAW, 76, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 40, SFX_BP, 64, SFX_ACID, 120, SFX_TAG_CRI, 0),  /* CROW */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 44, SFX_BP, 64, SFX_ACID, 72, SFX_TAG_CRI, 0),  /* HAWK */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 49, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* GULL */
    SFX_PATCH_DL(SFX_SAW, 83, 64, 1, 64, SFX_MOD_DROP, 40, 127, 0, 50, SFX_BP, 64, SFX_ACID, 118, SFX_TAG_CRI, 0),  /* RAZOR */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* SHRILL */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 68, SFX_TAG_CRI, 0),  /* KEEN */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 110, SFX_TAG_CRI, 0),  /* PIERCE */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 72, SFX_TAG_CRI, 0),  /* NEEDLE */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* SPIKE */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 109, SFX_TAG_CRI, 0),  /* FANG */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 110, SFX_TAG_CRI, 0),  /* CLAW */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 39, SFX_BP, 64, SFX_ACID, 102, SFX_TAG_CRI, 0),  /* HARPY */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 101, SFX_TAG_CRI, 0),  /* GHOUL */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* GARGLE */
    SFX_PATCH_DL(SFX_SAW, 78, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 15, SFX_BP, 64, SFX_ACID, 90, SFX_TAG_CRI, 0),  /* THROAT */
    SFX_PATCH_DL(SFX_SAW, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 80, SFX_TAG_CRI, 0),  /* LUNGS */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 89, SFX_TAG_CRI, 0),  /* SHOUT */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 10, SFX_BP, 64, SFX_ACID, 110, SFX_TAG_CRI, 0),  /* VOX */
    /* générés : C. Acid */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 5, 0, SFX_LP, 63, SFX_ACID, 68, SFX_TAG_ACID, 0),  /* SQUELCH */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 68, SFX_ACID, 90, SFX_TAG_ACID, 0),  /* BUBBLE */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 7, 0, SFX_LP, 80, SFX_ACID, 90, SFX_TAG_ACID, 0),  /* SLIME */
    SFX_PATCH_DL(SFX_SQR, 50, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 110, SFX_ACID, 90, SFX_TAG_ACID, 0),  /* TOXIN */
    SFX_PATCH_DL(SFX_SAW, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 9, 0, SFX_LP, 80, SFX_ACID, 72, SFX_TAG_ACID, 0),  /* VENOM */
    SFX_PATCH_DL(SFX_SQR, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 80, SFX_ACID, 75, SFX_TAG_ACID, 0),  /* BILE */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 14, SFX_LP, 35, SFX_ACID, 91, SFX_TAG_ACID, 0),  /* CAUSTIC */
    SFX_PATCH_DL(SFX_SQR, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 15, 0, SFX_LP, 95, SFX_ACID, 110, SFX_TAG_ACID, 0),  /* CORRODE */
    SFX_PATCH_DL(SFX_SQR, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 61, SFX_ACID, 57, SFX_TAG_ACID, 0),  /* ETCH */
    SFX_PATCH_DL(SFX_SAW, 50, 64, 1, 64, SFX_MOD_OFF, 64, 127, 7, 4, SFX_LP, 85, SFX_ACID, 37, SFX_TAG_ACID, 0),  /* LEMON */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 80, SFX_ACID, 41, SFX_TAG_ACID, 0),  /* VINEGAR */
    SFX_PATCH_DL(SFX_SAW, 78, 64, 1, 64, SFX_MOD_OFF, 64, 127, 10, 0, SFX_LP, 80, SFX_ACID, 75, SFX_TAG_ACID, 0),  /* BLEACH */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 3, 0, SFX_LP, 84, SFX_ACID, 60, SFX_TAG_ACID, 0),  /* HYDRA */
    SFX_PATCH_DL(SFX_SAW, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_ACID, 88, SFX_TAG_ACID, 0),  /* LIQUID */
    SFX_PATCH_DL(SFX_SAW, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 80, SFX_ACID, 57, SFX_TAG_ACID, 0),  /* GOO */
    SFX_PATCH_DL(SFX_SQR, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 2, 16, SFX_LP, 84, SFX_ACID, 90, SFX_TAG_ACID, 0),  /* OOZE */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RAND, 127, 127, 40, 0, SFX_LP, 80, SFX_ACID, 90, SFX_TAG_ACID, 0),  /* FIZZ */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 12, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_ACID, 0),  /* NEON */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 80, SFX_ACID, 60, SFX_TAG_ACID, 0),  /* LYSERG */
    /* générés : D. Variantes d'ACID */
    SFX_PATCH_DL(SFX_SQR, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 110, SFX_TAG_ACID, 0),  /* QUACK */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 103, SFX_TAG_ACID, 0),  /* WOBBLE */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_ACID, 0),  /* YAWN */
    SFX_PATCH_DL(SFX_SQR, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_WAH, 65, SFX_TAG_ACID, 0),  /* MOUTH */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 100, SFX_SING, 111, SFX_TAG_ACID, 0),  /* TALK */
    SFX_PATCH_DL(SFX_SQR, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 10, 0, SFX_LP, 90, SFX_GROWL, 100, SFX_TAG_ACID, 0),  /* GRIND */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 110, SFX_TAG_ACID, 0),  /* CHEW */
    SFX_PATCH_DL(SFX_SQR, 45, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 100, SFX_VOWEL, 75, SFX_TAG_ACID, 0),  /* PLINK */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 100, SFX_VOWEL, 91, SFX_TAG_ACID, 0),  /* TING */
    SFX_PATCH_DL(SFX_SAW, 45, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 60, SFX_TAG_ACID, 0),  /* PLUCK */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_SING, 110, SFX_TAG_ACID, 0),  /* HARP */
    SFX_PATCH_DL(SFX_SQR, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 30, 0, SFX_LP, 90, SFX_CRUSH, 127, SFX_TAG_ACID, 0),  /* STRING */
    SFX_PATCH_DL(SFX_SQR, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 60, SFX_TAG_ACID, 0),  /* CHOIR */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 100, SFX_VOWEL, 80, SFX_TAG_ACID, 0),  /* CHANT */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 70, SFX_TAG_ACID, 0),  /* DUCK */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_GROWL, 116, SFX_TAG_ACID, 0),  /* FROG */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_PING, 78, SFX_TAG_ACID, 0),  /* BURP */
    SFX_PATCH_DL(SFX_SQR, 83, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_WAH, 54, SFX_TAG_ACID, 0),  /* GULP */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_WAH, 59, SFX_TAG_ACID, 0),  /* MUNCH */
    SFX_PATCH_DL(SFX_SAW, 32, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 90, SFX_COMB, 60, SFX_TAG_ACID, 0),  /* SPIT */
    /* générés : E. FX de hauteur */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_RAND, 113, 127, 10, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX, 0),  /* ZAP */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_SIREN, 3, 127, 0, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX, 0),  /* PEW */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_DROP, 65, 127, 21, 0, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_FX, 0),  /* PIOU */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 47, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* BLASTER */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_RAND, 0, 127, 0, 0, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_FX, 0),  /* PHASER */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RAND, 117, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* UFO */
    SFX_PATCH_DL(SFX_FM, 127, 64, 1, 64, SFX_MOD_RISE, 127, 127, 3, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* SONAR */
    SFX_PATCH_DL(SFX_SAW, 64, 64, 1, 64, SFX_MOD_SIREN, 0, 127, 0, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX, 0),  /* ALARM */
    SFX_PATCH_DL(SFX_FM, 114, 64, 1, 64, SFX_MOD_DROP, 20, 127, 32, 0, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_FX, 0),  /* BEEP */
    SFX_PATCH_DL(SFX_SQR, 64, 64, 1, 64, SFX_MOD_SIREN, 52, 127, 0, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX, 0),  /* BLEEP */
    SFX_PATCH_DL(SFX_SQR, 114, 64, 1, 64, SFX_MOD_DROP, 16, 127, 0, 0, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_FX, 0),  /* CHIRP */
    SFX_PATCH_DL(SFX_SQR, 83, 64, 1, 64, SFX_MOD_RAND, 127, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* TWEET */
    SFX_PATCH_DL(SFX_SAW, 127, 64, 1, 64, SFX_MOD_SIREN, 112, 127, 17, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_FX, 0),  /* DROID */
    SFX_PATCH_DL(SFX_SQR, 127, 64, 1, 64, SFX_MOD_DROP, 127, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* ROBOT */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_SIREN, 127, 127, 15, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* WARP */
    SFX_PATCH_DL(SFX_SQR, 127, 64, 1, 64, SFX_MOD_DROP, 19, 127, 38, 0, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_FX, 0),  /* BOING */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RAND, 127, 127, 19, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* ZIP */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_DROP, 127, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* ZOOM */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RAND, 92, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* ROCKET */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RAND, 127, 127, 0, 0, SFX_HP, 64, SFX_ACID, 20, SFX_TAG_FX, 0),  /* METEOR */
    /* générés : F. Bruit */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 50, SFX_TAG_NOISE, 0),  /* STEAM */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OPEN, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 30, SFX_TAG_NOISE, 0),  /* WIND */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 50, SFX_TAG_NOISE, 0),  /* STORM */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 50, SFX_TAG_NOISE, 0),  /* RAIN */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 50, SFX_TAG_NOISE, 0),  /* SURF */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_BP, 64, SFX_ACID, 70, SFX_TAG_NOISE, 0),  /* SPRAY */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 64, SFX_TAG_NOISE, 0),  /* SAND */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 61, SFX_TAG_NOISE, 0),  /* DUST */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 46, SFX_TAG_NOISE, 0),  /* ASH */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 90, SFX_TAG_NOISE, 0),  /* STATIC */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 50, SFX_TAG_NOISE, 0),  /* RADIO */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 67, SFX_TAG_NOISE, 0),  /* VINYL */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 64, SFX_ACID, 50, SFX_TAG_NOISE, 0),  /* BREATH */
    SFX_PATCH_DL(SFX_NOISE, 64, 64, 1, 64, SFX_MOD_OFF, 64, 127, 0, 0, SFX_HP, 64, SFX_ACID, 60, SFX_TAG_NOISE, 0),  /* SHAKER */
    /* générés : G. Sweeps */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 88, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 127),  /* LIFT */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 127),  /* CLIMB */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX, 76),  /* SOAR */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OPEN, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 127),  /* SURGE */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX, 127),  /* RUSH */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 101, 127, 0, 0, SFX_LP, 90, SFX_WAH, 103, SFX_TAG_FX, 63),  /* FLARE */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_WAH, 101, SFX_TAG_FX, 76),  /* BURST */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 104, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 56),  /* LAUNCH */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX, 127),  /* UPLIFT */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 85, 127, 0, 0, SFX_LP, 90, SFX_ACID, 111, SFX_TAG_FX, 127),  /* ASCEND */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 61, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX, 127),  /* TAKEOFF */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_OPEN, 66, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 82),  /* SPRINT */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 100, SFX_TAG_FX, 82),  /* ESCAPE */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 100, 127, 0, 0, SFX_LP, 90, SFX_ACID, 117, SFX_TAG_FX, 76),  /* FLEE */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 110, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 71),  /* JUMP */
    SFX_PATCH_DL(SFX_SQR, 96, 64, 1, 64, SFX_MOD_RISE, 91, 127, 0, 0, SFX_LP, 90, SFX_WAH, 110, SFX_TAG_FX, 127),  /* LEAP */
    SFX_PATCH_DL(SFX_SAW, 96, 64, 1, 64, SFX_MOD_RISE, 83, 127, 0, 0, SFX_LP, 90, SFX_ACID, 110, SFX_TAG_FX, 98),  /* VAULT */
    /* générés : H. Bitmask */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 11, 0, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* PIXEL */
    SFX_PATCH_DL(SFX_MASK, 96, 64, 18, 0, SFX_MOD_OFF, 64, 127, 0, 50, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* BYTE */
    SFX_PATCH_DL(SFX_MASK, 88, 64, 15, 0, SFX_MOD_OFF, 64, 127, 7, 28, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* NIBBLE */
    SFX_PATCH_DL(SFX_MASK, 88, 64, 15, 56, SFX_MOD_OFF, 64, 127, 0, 45, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* CHIP */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 6, 48, SFX_MOD_MORPH, 0, 127, 8, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* MOSAIC */
    SFX_PATCH_DL(SFX_MASK, 45, 64, 10, 40, SFX_MOD_OFF, 64, 127, 0, 58, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* GRID */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 0, 0, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* PRISM */
    SFX_PATCH_DL(SFX_MASK, 32, 64, 21, 0, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 0, SFX_ACID, 6, SFX_TAG_FX, 0),  /* CRYSTAL */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 0, 77, SFX_MOD_OFF, 64, 127, 0, 2, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* GLASS */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 12, 0, SFX_MOD_MORPH, 0, 120, 10, 13, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* FROST */
    SFX_PATCH_DL(SFX_MASK, 32, 64, 6, 55, SFX_MOD_MORPH, 64, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* ICE */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 26, 40, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* MIST */
    SFX_PATCH_DL(SFX_MASK, 83, 64, 19, 24, SFX_MOD_MORPH, 64, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* HAZE */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 0, 18, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* HALO */
    SFX_PATCH_DL(SFX_MASK, 50, 64, 15, 19, SFX_MOD_MORPH, 64, 127, 0, 55, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* AURA */
    SFX_PATCH_DL(SFX_MASK, 88, 64, 27, 17, SFX_MOD_OFF, 64, 127, 0, 57, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* DREAM */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 13, 40, SFX_MOD_OFF, 64, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* CLOUD */
    SFX_PATCH_DL(SFX_MASK, 32, 64, 18, 14, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 0, SFX_ACID, 6, SFX_TAG_FX, 0),  /* SILK */
    SFX_PATCH_DL(SFX_MASK, 32, 64, 0, 0, SFX_MOD_MORPH, 0, 127, 0, 0, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* SATIN */
    SFX_PATCH_DL(SFX_MASK, 88, 64, 15, 0, SFX_MOD_OFF, 64, 127, 0, 51, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* FLUTE */
    SFX_PATCH_DL(SFX_MASK, 50, 64, 15, 0, SFX_MOD_OFF, 64, 127, 0, 39, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* ORGAN */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 8, 0, SFX_MOD_OFF, 0, 127, 0, 4, SFX_LP, 30, SFX_ACID, 6, SFX_TAG_FX, 0),  /* REED */
    SFX_PATCH_DL(SFX_MASK, 64, 64, 5, 0, SFX_MOD_MORPH, 0, 127, 19, 0, SFX_LP, 0, SFX_ACID, 6, SFX_TAG_FX, 0),  /* OBOE */
    SFX_PATCH_DL(SFX_MASK, 88, 64, 15, 0, SFX_MOD_OFF, 64, 127, 0, 23, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* CELESTE */
    SFX_PATCH_DL(SFX_MASK, 96, 64, 15, 57, SFX_MOD_OFF, 64, 127, 0, 38, SFX_LP, 64, SFX_ACID, 40, SFX_TAG_METAL, 0),  /* TEMPLE */
    /* ---- presets générés : fin ---- */
};
_Static_assert(NELEM(SFX_PATCHES) == NELEM(SFX_PRESETS), "un patch par preset");

static const engine_t ENG_SFX = {
    .name = "TOXIC",
    .page_title = {"FILT", "MOVE"},
    .edit = {
        {"CUT", F_INT, 0, 127, 90, 0, 0},
        {"RESO", F_PCT, 0, 127, 64, 0, 0},
        {"ENV", F_PCT, 0, 127, 64, 0, 0},
        {"DECAY", F_INT, 0, 127, 40, 0, 0},
        {"SCOOP", F_PCT, 0, 127, 0, 0, 0},
        {"ROUGH", F_PCT, 0, 127, 0, 0, 0},
        {"AMNT", F_PCT, 0, 127, 0, 0, 0},
        {"SPEED", F_INT, 0, 127, 64, 0, 0},
    },
    .presets = SFX_PRESETS,
    .npresets = NELEM(SFX_PRESETS),
    .note_on = sfx_note_on,
    .render = sfx_render,
    .block = sfx_block,
    .knob = {P_E0, P_E1, P_E2, P_E3},
    .mem = sizeof(sfx_part_t),
};
