/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Générateur de presets TOXIC (prototype sur le Mac, hors firmware) : complète la banque jusqu'à ~200 presets par
 * des variations « aléatoires guidées » des presets validés à l'écoute.
 *
 *   proto/sfx_gen.sh      (compile, écrit les WAV gen_NNN_NOM.wav et presets.txt dans build/proto/gen)
 *
 * Méthode, famille par famille (les familles A à H de docs/sfx-structure.md § 2) :
 *   1. on tire un PARENT parmi les presets validés de la famille ;
 *   2. on change quelques réglages (chacun avec une probabilité ~1/2) : soit un petit écart autour de la valeur du
 *      parent, soit (plus rarement) une valeur tirée dans la plage permise pour la famille. Les choix (onde, filtre,
 *      variante, type de MOD, masque) restent dans ceux de la famille ;
 *   3. on GARDE le candidat seulement s'il passe tous les contrôles :
 *        - il sonne (pas de silence), aucune voix au-dessus de VOICE_FS, aucun échantillon saturé dans le mix ;
 *        - son niveau et sa brillance restent dans ce qu'on trouve chez les presets validés (pas de son minuscule ni
 *          de son plus perçant que le plus perçant validé) ;
 *        - son coût CPU (instructions par échantillon et par voix, 8 notes, compteur de macOS) ne dépasse pas celui du
 *          preset validé le plus cher ;
 *        - il est assez DIFFÉRENT de tous les presets déjà dans la banque (distance entre « empreintes » : énergie par
 *          bande et par moment de la phrase jouée).
 * Le tirage est reproductible (graine fixe) : relancer donne les mêmes presets.
 * Le résultat est du code C à recopier dans SFX_PRESETS[] et SFX_PATCHES[] (proto/sfx_gen_insert.py le fait). */
#define main sfx_wav_main                               /* on reprend l'hôte et la partition du prototype WAV */
#include "sfx_wav.c"
#undef main
#include <math.h>
#include <libproc.h>
#include <unistd.h>

/* ------------------------------------------------------------ hasard reproductible --- */
static uint32_t rng = 0x70C1Cu;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int rint_(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }
static int chance(int pct) { return (int)(rnd() % 100u) < pct; }
/* un réglage : gardé (50 %), petit écart autour du parent (35 %), ou tiré dans [lo, hi] (15 %) */
static int mut(int v, int lo, int hi, int spread)
{
    int r = (int)(rnd() % 100u);
    if (r < 50)
        return v < lo ? lo : v > hi ? hi : v;
    if (r < 85)
        v += rint_(-spread, spread);
    else
        v = rint_(lo, hi);
    return v < lo ? lo : v > hi ? hi : v;
}
/* PITCH : seulement des intervalles musicaux (demi-tons), convertis dans l'échelle du patch (64 = 0) */
static int pitch_of(int semis)
{
    int p = 64 + (semis >= 0 ? (semis * 63 + 23) / 24 : -((-semis * 63 + 23) / 24));
    return p;
}
static int pick_pitch(const int *set, int n) { return pitch_of(set[rnd() % (uint32_t)n]); }

/* ------------------------------------------------------------ les familles --- */
enum { FAM_A, FAM_B, FAM_C, FAM_D, FAM_E, FAM_F, FAM_G, FAM_H, NFAM };
static const struct {
    const char *title;
    const char *parents[8];
    int quota;
    const char *names[40];                              /* noms à donner, dans l'ordre (ASCII, 8 caractères au plus) */
} FAM[NFAM] = {
    {"A. FM / métal", {"BELL", "METAL"}, 22,
     {"GONG", "ANVIL", "CLANG", "TINK", "CHIME", "RIVET", "BOLT", "STEEL", "CHROME", "IRON", "BRASS", "ZINC",
      "COBALT", "TITAN", "NICKEL", "FORGE", "HAMMER", "SPRING", "PIPE", "TUBE", "CYMBAL", "BLADE", "WIRE", "RAIL",
      "CHAIN", "GEAR", "NAIL", "SCREW"}},
    {"B. Cris", {"SHRIEK", "STRIDENT", "SEC", "CRI"}, 25,
     {"HOWL", "YELP", "SQUEAL", "WAIL", "SCREECH", "CROW", "HAWK", "GULL", "RAZOR", "SHRILL", "KEEN", "PIERCE",
      "NEEDLE", "SPIKE", "FANG", "CLAW", "STRIX", "HARPY", "GHOUL", "GARGLE", "THROAT", "LUNGS", "SHOUT", "CALL",
      "VOX", "BARK", "HISSY", "SNARL", "WHINE", "CACKLE"}},
    {"C. Acid", {"ACID", "ACID SQR", "ACID HI"}, 20,
     {"SQUELCH", "BUBBLE", "SLIME", "TOXIN", "VENOM", "BILE", "CAUSTIC", "CORRODE", "ETCH", "SOUR", "LEMON",
      "VINEGAR", "BLEACH", "HYDRA", "LIQUID", "GOO", "OOZE", "FIZZ", "NEON", "LYSERG", "ACIDIC", "BURN", "SIZZLE"}},
    {"D. Variantes d'ACID", {"WOW", "GROWL", "VOWEL", "CRUSH", "SING", "PING", "WAH", "COMB"}, 20,
     {"QUACK", "WOBBLE", "YAWN", "MOUTH", "TALK", "GRIND", "CHEW", "PLINK", "TING", "PLUCK", "HARP", "STRING",
      "CHOIR", "CHANT", "DUCK", "FROG", "BURP", "GULP", "MUNCH", "SPIT", "GNASH", "YAP", "BABBLE"}},
    {"E. FX de hauteur", {"LASER", "SIREN", "BLIPS", "RISER"}, 22,
     {"ZAP", "PEW", "PIOU", "BLASTER", "PHASER", "UFO", "RADAR", "SONAR", "ALARM", "KLAXON", "BEEP", "BLEEP",
      "CHIRP", "TWEET", "DROID", "ROBOT", "WARP", "BOING", "ZIP", "ZOOM", "ROCKET", "METEOR", "SPARK", "COMET"}},
    {"F. Bruit", {"HISS"}, 15,
     {"STEAM", "WIND", "STORM", "RAIN", "SURF", "SPRAY", "SAND", "DUST", "ASH", "STATIC", "RADIO", "VINYL",
      "BREATH", "SHAKER", "FUZZ", "AIR", "GAS", "SMOKE"}},
    {"G. Sweeps", {"WAH UP", "WAH OPEN", "REL UP", "REL CRI", "REL ZAP", "REL OPEN"}, 17,
     {"LIFT", "CLIMB", "SOAR", "SURGE", "RUSH", "FLARE", "BURST", "LAUNCH", "UPLIFT", "ASCEND", "TAKEOFF",
      "SPRINT", "ESCAPE", "FLEE", "JUMP", "LEAP", "VAULT", "BOUNCE", "SLING"}},
    {"H. Bitmask", {"BITS", "SCAN", "DRIFT", "VELVET", "SHARDS"}, 25,
     {"PIXEL", "BYTE", "NIBBLE", "CHIP", "MOSAIC", "GRID", "PRISM", "CRYSTAL", "GLASS", "FROST", "ICE", "MIST",
      "HAZE", "HALO", "AURA", "DREAM", "CLOUD", "SILK", "SATIN", "FLUTE", "ORGAN", "REED", "OBOE", "CELESTE",
      "TEMPLE", "CHAPEL", "LULLABY", "LANTERN"}},
};

static const int SEMIS_LOW[] = {-12, -7, -5, 0, 0, 5, 7, 12};
static const int SEMIS_MID[] = {-5, 0, 0, 0, 5, 7, 12};
static const int SEMIS_HIGH[] = {0, 5, 7, 12, 12, 19, 24};

/* les variations d'une famille : modifie la copie (pr, pa) du parent */
static void mutate(int fam, preset_t *pr, sfx_patch_t *pa)
{
    int8_t *e = pr->e;
    uint8_t *v = pr->env;
    switch (fam) {
    case FAM_A:                                         /* FM : rapport, indice, RING, enveloppe longue */
        pa->ratio = (uint8_t)(chance(60) ? rint_(0, 15) : pa->ratio);
        pa->index = (uint8_t)mut(pa->index, 40, 127, 20);
        pa->ring = (uint8_t)mut(pa->ring, 0, 90, 25);
        pa->drive = (uint8_t)mut(pa->drive, 0, 80, 20);
        if (chance(40)) pa->pitch = (uint8_t)pick_pitch(SEMIS_MID, NELEM(SEMIS_MID));
        e[2] = (int8_t)mut(e[2], 40, 127, 20);
        e[3] = (int8_t)mut(e[3], 40, 127, 20);
        e[5] = (int8_t)mut(e[5], 0, 40, 15);
        v[1] = (uint8_t)mut(v[1], 40, 127, 20);
        v[3] = (uint8_t)mut(v[3], 30, 110, 20);
        break;
    case FAM_B:                                         /* cris : filtre BP, SCOOP, ROUGH */
        e[0] = (int8_t)mut(e[0], 80, 115, 8);
        e[1] = (int8_t)mut(e[1], 90, 127, 10);
        e[2] = (int8_t)mut(e[2], 30, 100, 20);
        e[3] = (int8_t)mut(e[3], 8, 80, 15);
        e[4] = (int8_t)mut(e[4], 0, 100, 25);
        e[5] = (int8_t)mut(e[5], 20, 127, 25);
        pa->ring = (uint8_t)mut(pa->ring, 0, 60, 20);
        pa->drive = (uint8_t)mut(pa->drive, 60, 120, 15);
        if (chance(35)) pa->pitch = (uint8_t)pick_pitch(SEMIS_MID, NELEM(SEMIS_MID));
        v[1] = (uint8_t)mut(v[1], 8, 60, 10);
        v[3] = (uint8_t)mut(v[3], 4, 60, 10);
        break;
    case FAM_C:                                         /* acid : LP résonant, accent, saturation, + un peu de
                                                         * SCOOP, ROUGH, bruit, RING (sinon les variations se
                                                         * ressemblent trop sur le même riff) */
        if (chance(30)) pa->wave = chance(50) ? SFX_SAW : SFX_SQR;
        e[0] = (int8_t)mut(e[0], 30, 110, 15);
        e[1] = (int8_t)mut(e[1], 70, 127, 12);
        e[2] = (int8_t)mut(e[2], 30, 127, 20);
        e[3] = (int8_t)mut(e[3], 5, 90, 15);
        e[4] = (int8_t)mut(e[4], 0, 60, 20);
        e[5] = (int8_t)mut(e[5], 0, 40, 15);
        pa->accent = (uint8_t)mut(pa->accent, 30, 127, 20);
        pa->drive = (uint8_t)mut(pa->drive, 20, 127, 25);
        pa->noise = (uint8_t)mut(pa->noise, 0, 30, 10);
        pa->ring = (uint8_t)mut(pa->ring, 0, 60, 20);
        if (chance(50)) pa->pitch = (uint8_t)pick_pitch(SEMIS_LOW, NELEM(SEMIS_LOW));
        break;
    case FAM_D:                                         /* variantes : une autre variante parfois, réglages autour */
        if (chance(35)) pa->algo = (uint8_t)rint_(SFX_WOW, SFX_COMB);
        if (chance(25)) pa->wave = chance(50) ? SFX_SAW : SFX_SQR;
        e[0] = (int8_t)mut(e[0], 40, 100, 12);
        e[1] = (int8_t)mut(e[1], 60, 127, 12);
        e[2] = (int8_t)mut(e[2], 40, 127, 15);
        e[3] = (int8_t)mut(e[3], 15, 100, 15);
        pa->drive = (uint8_t)mut(pa->drive, 40, 127, 20);
        if (chance(30)) pa->pitch = (uint8_t)pick_pitch(SEMIS_LOW, NELEM(SEMIS_LOW));
        break;
    case FAM_E:                                         /* FX de hauteur : type de MOD, écart, vitesse, forme */
        if (chance(35)) pa->mod_type = (uint8_t)rint_(SFX_MOD_DROP, SFX_MOD_RAND);
        if (chance(25)) pa->wave = (uint8_t)(chance(70) ? (chance(50) ? SFX_SAW : SFX_SQR) : SFX_FM);
        if (chance(20)) pa->ftype = chance(70) ? SFX_LP : SFX_HP;
        e[6] = (int8_t)mut(e[6], 10, 127, 25);
        e[7] = (int8_t)mut(e[7], 0, 127, 25);
        pa->mod_shape = (uint8_t)mut(pa->mod_shape, 0, 127, 30);
        e[0] = (int8_t)mut(e[0], 50, 120, 15);
        e[1] = (int8_t)mut(e[1], 30, 110, 20);
        pa->noise = (uint8_t)mut(pa->noise, 0, 60, 20);
        if (chance(35)) pa->pitch = (uint8_t)pick_pitch(SEMIS_HIGH, NELEM(SEMIS_HIGH));
        break;
    case FAM_F:                                         /* bruit : type de filtre, résonance, ROUGH */
        if (chance(40)) pa->ftype = (uint8_t)rint_(SFX_LP, SFX_HP);
        e[0] = (int8_t)mut(e[0], 60, 120, 15);
        e[1] = (int8_t)mut(e[1], 40, 127, 20);
        e[2] = (int8_t)mut(e[2], 0, 100, 25);
        e[3] = (int8_t)mut(e[3], 10, 80, 15);
        e[5] = (int8_t)mut(e[5], 0, 100, 25);
        pa->drive = (uint8_t)mut(pa->drive, 20, 90, 20);
        v[1] = (uint8_t)mut(v[1], 10, 90, 20);
        v[2] = (uint8_t)mut(v[2], 0, 60, 20);
        v[3] = (uint8_t)mut(v[3], 10, 70, 15);
        break;
    case FAM_G:                                         /* sweeps : MOD RISE / OPEN avec DELAY, MONO */
        if (chance(30)) pa->mod_type = chance(60) ? SFX_MOD_RISE : SFX_MOD_OPEN;
        pa->mod_delay = (uint8_t)(chance(50) ? SFX_DELAY_REL : mut(pa->mod_delay == SFX_DELAY_REL ? 76 : pa->mod_delay,
                                                                   40, 110, 15));
        e[6] = (int8_t)(pa->mod_type == SFX_MOD_OPEN ? mut(e[6], 60, 127, 20) : mut(e[6], 16, 48, 8));
        e[7] = (int8_t)mut(e[7], 90, 124, 8);
        pa->mod_shape = (uint8_t)mut(pa->mod_shape, 60, 127, 20);
        e[0] = (int8_t)mut(e[0], 40, 100, 12);
        pa->drive = (uint8_t)mut(pa->drive, 60, 127, 15);
        break;
    default:                                            /* bitmask : masque, balayage, MORPH, filtre */
        pa->ratio = (uint8_t)(chance(50) ? (chance(65) ? rint_(16, 31) : rint_(0, 15)) : pa->ratio);
        pa->index = (uint8_t)mut(pa->index, 0, 80, 20);
        if (chance(30)) pa->mod_type = chance(70) ? SFX_MOD_MORPH : SFX_MOD_OFF;
        e[6] = (int8_t)mut(e[6], 10, 70, 15);
        e[7] = (int8_t)mut(e[7], 5, 45, 8);
        e[0] = (int8_t)mut(e[0], 60, 127, 15);
        e[2] = (int8_t)mut(e[2], 0, 100, 25);
        pa->noise = (uint8_t)mut(pa->noise, 0, 20, 8);
        pa->ring = (uint8_t)mut(pa->ring, 0, 60, 20);
        if (chance(35)) pa->pitch = (uint8_t)pick_pitch(SEMIS_LOW, NELEM(SEMIS_LOW));
        v[0] = (uint8_t)mut(v[0], 0, 40, 10);
        v[3] = (uint8_t)mut(v[3], 10, 80, 15);
        break;
    }
}

/* ------------------------------------------------------------ mesures --- */
static uint64_t insns(void)
{
    struct rusage_info_v4 ri;
    proc_pid_rusage(getpid(), RUSAGE_INFO_V4, (rusage_info_t *)&ri);
    return ri.ri_instructions;
}

/* coût : instructions par échantillon et par voix, 8 notes tenues au do 4 (comme le banc de docs/sfx-structure.md) */
static double cpu_cost(const preset_t *pr, const sfx_patch_t *pa)
{
    track_t *t = &trk[0];
    int32_t out[CTL];
    const int NB = 1500;
    uint64_t i0;
    memset(t, 0, sizeof *t);
    memset(eng_mem, 0, sizeof eng_mem);
    sfx_patch_write(0, pa);
    for (int k = 0; k < 8; k++)
        t->p[P_E0 + k] = pr->e[k];
    for (int k = 0; k < NVOICE; k++) {
        voice_t *v = &t->v[k];
        v->note = (uint8_t)(60 + (k % 4) * 3);
        v->vel = 110;
        v->gate = v->active = 1;
        v->stage = 2;
        v->age = (uint32_t)k + 1u;
        v->pitch16 = v->note * 16;
        ENG_SFX.note_on(t, v);
    }
    i0 = insns();
    for (int b = 0; b < NB; b++) {
        ENG_SFX.block(t);
        memset(out, 0, sizeof out);
        for (int k = 0; k < NVOICE; k++) {
            voice_t *v = &t->v[k];
            vmod_t m;
            memset(&m, 0, sizeof m);
            m.pitch16 = v->pitch16;
            m.inc = pitch_inc((uint32_t)v->pitch16);
            m.amp0 = m.amp1 = m.envq15 = 20000;
            m.shape = 64 << 8;
            ENG_SFX.render(t, v, out, CTL, &m);
        }
    }
    return (double)(insns() - i0) / ((double)NB * CTL * NVOICE);
}

/* empreinte : énergie (dB) dans 6 bandes d'octave doubles, sur 8 moments de la phrase ; + niveau et brillance */
#define NSEG 8
#define NBAND 6
#define NF 2048
typedef struct { float f[NSEG * NBAND]; float db, cen; } print_t;

static void fft(float *re, float *im, int n)
{
    for (int i = 1, j = 0; i < n; i++) {
        int b = n >> 1;
        for (; j & b; b >>= 1) j ^= b;
        j ^= b;
        if (i < j) { float t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (int len = 2; len <= n; len <<= 1) {
        float a = -6.2831853f / (float)len, wr = cosf(a), wi = sinf(a);
        for (int i = 0; i < n; i += len) {
            float ur = 1, ui = 0;
            for (int k = 0; k < len / 2; k++) {
                float xr = re[i + k], xi = im[i + k];
                float yr = re[i + k + len / 2] * ur - im[i + k + len / 2] * ui;
                float yi = re[i + k + len / 2] * ui + im[i + k + len / 2] * ur;
                re[i + k] = xr + yr; im[i + k] = xi + yi;
                re[i + k + len / 2] = xr - yr; im[i + k + len / 2] = xi - yi;
                float t = ur * wr - ui * wi; ui = ur * wi + ui * wr; ur = t;
            }
        }
    }
}

static void fingerprint(const int16_t *s, uint32_t n, print_t *p)
{
    static float re[NF], im[NF];
    double tot = 0, cen = 0, en = 0;
    static const float EDGE[NBAND + 1] = {20, 160, 640, 1600, 4000, 9000, 22050};
    for (uint32_t i = 0; i < n; i++)
        en += (double)s[i] * s[i];
    p->db = (float)(10.0 * log10(en / n / (32768.0 * 32768.0) + 1e-12));
    for (int g = 0; g < NSEG; g++) {
        uint32_t at = (uint32_t)((uint64_t)n * (2u * (uint32_t)g + 1u) / (2u * NSEG));
        double band[NBAND] = {0};
        if (at + NF / 2 > n) at = n - NF / 2;
        if (at < NF / 2) at = NF / 2;
        for (int i = 0; i < NF; i++) {
            re[i] = s[at - NF / 2 + (uint32_t)i] / 32768.0f * (0.5f - 0.5f * cosf(6.2831853f * (float)i / NF));
            im[i] = 0;
        }
        fft(re, im, NF);
        for (int k = 1; k < NF / 2; k++) {
            float fr = (float)k * FS / NF, e2 = re[k] * re[k] + im[k] * im[k];
            for (int b = 0; b < NBAND; b++)
                if (fr >= EDGE[b] && fr < EDGE[b + 1]) band[b] += e2;
            tot += e2;
            cen += e2 * fr;
        }
        for (int b = 0; b < NBAND; b++)
            p->f[g * NBAND + b] = (float)(10.0 * log10(band[b] + 1e-9));
    }
    p->cen = (float)(cen / (tot + 1e-12));
}

static float dist(const print_t *a, const print_t *b)
{
    double d = 0;
    for (int i = 0; i < NSEG * NBAND; i++) {
        float x = a->f[i] - b->f[i];
        if (x > 30) x = 30;                             /* une bande presque vide ne domine pas tout */
        if (x < -30) x = -30;
        d += (double)x * x;
    }
    return (float)sqrt(d / (NSEG * NBAND));
}

/* ------------------------------------------------------------ sortie C --- */
static const char *const ID_WAVE[] = {"SFX_SAW", "SFX_SQR", "SFX_FM", "SFX_NOISE", "SFX_MASK"};
static const char *const ID_MOD[] = {"SFX_MOD_OFF", "SFX_MOD_DROP", "SFX_MOD_RISE", "SFX_MOD_SIREN", "SFX_MOD_RAND",
                                     "SFX_MOD_OPEN", "SFX_MOD_MORPH"};
static const char *const ID_FILT[] = {"SFX_LP", "SFX_BP", "SFX_HP"};
static const char *const ID_ALGO[] = {"SFX_ACID", "SFX_WOW", "SFX_GROWL", "SFX_VOWEL", "SFX_CRUSH", "SFX_SING",
                                      "SFX_PING", "SFX_WAH", "SFX_COMB"};
static const char *const ID_TAG[] = {"SFX_TAG_NONE", "SFX_TAG_METAL", "SFX_TAG_CRI", "SFX_TAG_ACID", "SFX_TAG_FX",
                                     "SFX_TAG_NOISE"};

#define MAXNEW 200
#ifndef PCT
#define PCT 5
#endif
static uint32_t rej[5];                                 /* refus : son, niveau / brillance, ressemblance, CPU */
static struct { preset_t pr; sfx_patch_t pa; int fam; const char *parent; double cpu; print_t fp; } NEW[MAXNEW];

static int find_preset(const char *name)
{
    for (uint32_t j = 0; j < ENG_SFX.npresets; j++)
        if (!strcmp(ENG_SFX.presets[j].name, name))
            return (int)j;
    return -1;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    const engine_t *e = &ENG_SFX;
    uint32_t per = (uint32_t)(SECONDS * FS) + CTL, nv = e->npresets, nnew = 0;
    int16_t *buf = calloc(per, sizeof *buf);
    print_t *ref = calloc(nv, sizeof *ref);
    double cpu_max = 0, db_min = 1e9, cen_max = 0, thr;
    float *pair = calloc(nv * nv, sizeof *pair);
    uint32_t npair = 0;
    char path[1024];
    FILE *out;
    if (!buf || !ref || !pair)
        return 1;

    /* les bornes viennent des presets validés */
    for (uint32_t j = 0; j < nv; j++) {
        stats_t st = {0, 0, 0, 0, 0};
        uint32_t n = play(e, &e->presets[j], &SFX_PATCHES[j], buf, per, &st, 0);
        double c = cpu_cost(&e->presets[j], &SFX_PATCHES[j]);
        fingerprint(buf, n, &ref[j]);
        if (c > cpu_max) cpu_max = c;
        if (ref[j].db < db_min) db_min = ref[j].db;
        if (ref[j].cen > cen_max) cen_max = ref[j].cen;
    }
    for (uint32_t a = 0; a < nv; a++)
        for (uint32_t b = a + 1; b < nv; b++)
            pair[npair++] = dist(&ref[a], &ref[b]);
    /* seuil de différence : le 5e centile (PCT) des distances entre presets validés. Les presets validés d'une même
     * famille sont souvent à 10-15 dB l'un de l'autre (REL CRI et REL ZAP bien moins) ; un seuil plus haut (15e
     * centile, ~17 dB) ne laissait passer presque aucune variation dans une famille (essayé le 2026-12-21) */
    for (uint32_t a = 1; a < npair; a++)                /* tri par insertion : ~560 valeurs */
        for (uint32_t b = a; b > 0 && pair[b] < pair[b - 1]; b--) {
            float t = pair[b]; pair[b] = pair[b - 1]; pair[b - 1] = t;
        }
    thr = pair[npair * PCT / 100];
    printf("distances entre presets validés : 5 %% %.1f, 10 %% %.1f, 15 %% %.1f, 25 %% %.1f, médiane %.1f dB\n",
           pair[npair * 5 / 100], pair[npair * 10 / 100], pair[npair * 15 / 100], pair[npair / 4], pair[npair / 2]);
    printf("bornes (presets validés) : CPU <= %.0f instr., niveau >= %.1f dB, brillance <= %.0f Hz, "
           "différence >= %.2f dB\n", cpu_max, db_min - 3, cen_max, thr);

    for (int f = 0; f < NFAM; f++) {
        int got = 0, tries = 0, np = 0, parents[8];
        for (int k = 0; k < 8 && FAM[f].parents[k]; k++) {
            parents[np] = find_preset(FAM[f].parents[k]);
            if (parents[np] < 0) { printf("parent %s introuvable\n", FAM[f].parents[k]); return 1; }
            np++;
        }
        while (got < FAM[f].quota && tries < 3000) {
            int pj = parents[rnd() % (uint32_t)np], ok = 1;
            preset_t pr = e->presets[pj];
            sfx_patch_t pa = SFX_PATCHES[pj];
            stats_t st = {0, 0, 0, 0, 0};
            print_t fp;
            uint32_t n;
            double c;
            tries++;
            mutate(f, &pr, &pa);
            n = play(e, &pr, &pa, buf, per, &st, 0);
            if (!st.nonzero || st.vpeak > VOICE_FS || st.clipped) {
                rej[0]++;
                continue;
            }
            fingerprint(buf, n, &fp);
            if (fp.db < db_min - 3 || fp.cen > cen_max) {
                rej[1]++;
                continue;
            }
            for (uint32_t j = 0; j < nv && ok; j++)
                ok = dist(&fp, &ref[j]) >= thr;
            for (uint32_t j = 0; j < nnew && ok; j++)
                ok = dist(&fp, &NEW[j].fp) >= thr;
            if (!ok) {
                rej[2]++;
                continue;
            }
            c = cpu_cost(&pr, &pa);
            if (c > cpu_max) {
                rej[3]++;
                continue;
            }
            pr.name = FAM[f].names[got];
            if (!pr.name || find_preset(pr.name) >= 0) { printf("nom manquant ou pris (%s)\n", FAM[f].title); return 1; }
            NEW[nnew].pr = pr;
            NEW[nnew].pa = pa;
            NEW[nnew].fam = f;
            NEW[nnew].parent = e->presets[pj].name;
            NEW[nnew].cpu = c;
            NEW[nnew].fp = fp;
            snprintf(path, sizeof path, "%s/gen_%03u_%s.wav", dir, nv + nnew + 1u, pr.name);
            write_wav(path, buf, n);
            nnew++;
            got++;
        }
        printf("%-22s %2d / %2d  (%d essais ; refus : son %u, niveau %u, ressemblance %u, CPU %u)\n", FAM[f].title,
               got, FAM[f].quota, tries, rej[0], rej[1], rej[2], rej[3]);
        memset(rej, 0, sizeof rej);
    }

    snprintf(path, sizeof path, "%s/presets.txt", dir);
    out = fopen(path, "w");
    if (!out)
        return 1;
    fprintf(out, "/* ---- SFX_PRESETS ---- */\n");
    for (uint32_t j = 0; j < nnew; j++) {
        const preset_t *p = &NEW[j].pr;
        if (!j || NEW[j].fam != NEW[j - 1].fam)
            fprintf(out, "    /* générés : %s */\n", FAM[NEW[j].fam].title);
        fprintf(out, "    {\"%s\", {%d, %d, %d, %d, %d, %d, %d, %d}, {%d, %d, %d, %d}, %d, %d, FX(%d, %d, %d, %d), PAT(%d)},"
                     "  /* de %s */\n", p->name, p->e[0], p->e[1], p->e[2], p->e[3], p->e[4], p->e[5], p->e[6], p->e[7],
                p->env[0], p->env[1], p->env[2], p->env[3], p->fenv, p->mono, p->fx[0] - 1, p->fx[1] - 1, p->fx[2] - 1,
                p->fx[3] - 1, p->pat, NEW[j].parent);
    }
    fprintf(out, "/* ---- SFX_PATCHES ---- */\n");
    for (uint32_t j = 0; j < nnew; j++) {
        const sfx_patch_t *a = &NEW[j].pa;
        if (!j || NEW[j].fam != NEW[j - 1].fam)
            fprintf(out, "    /* générés : %s */\n", FAM[NEW[j].fam].title);
        fprintf(out, "    SFX_PATCH_DL(%s, %d, %d, %d, %d, %s, %d, %d, %d, %d, %s, %d, %s, %d, %s, %d),  /* %s */\n",
                ID_WAVE[a->wave], a->pitch, a->fine, a->ratio, a->index, ID_MOD[a->mod_type], a->mod_shape, a->osc,
                a->noise, a->ring, ID_FILT[a->ftype], a->accent, ID_ALGO[a->algo], a->drive, ID_TAG[a->tag],
                a->mod_delay, NEW[j].pr.name);
    }
    fclose(out);
    printf("-> %u presets générés : %s/presets.txt et %s/gen_*.wav ; banque totale %u\n", nnew, dir, dir, nv + nnew);
    free(buf);
    free(ref);
    free(pair);
    return 0;
}
