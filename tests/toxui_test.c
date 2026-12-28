/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* L'interface TOXIC (firmware/src/tox_ui.c) dans la machine simulée de web/emu/felucca_web.c : le vrai firmware, les vrais boutons, le vrai écran.
 *   toxui_test ui [DOSSIER]          les pages, les boutons, REC, l'extinction ; avec un dossier, y écrit les écrans (.ppm)
 *   toxui_test algos K N [DOSSIER]   un algo sur N à partir du K-ième, avec tous ses presets (N morceaux : à lancer en parallèle)
 *   toxui_test flash [DOSSIER]       les patterns en flash : quand ils s'ecrivent, le rallumage, la coupure de courant, une puce inconnue
 *   toxui_test accords [DOSSIER]     REC a l'arret : plusieurs notes par pas, et la page STEP
 *   toxui_test patterns [DOSSIER]    les 16 patterns : SAVE, PLAY sur PATT, SEQ + touche, le changement au bon pas, l'accord garde
 *   toxui_test liste                 les 527 presets, à comparer à ceux de la maquette (proto/maquette/liste.py)
 * À compiler avec -fsanitize=undefined,bounds (tests/run_tests.sh ; AddressSanitizer se bloque au lancement sur macOS 26). */
#include "../web/emu/felucca_web.c"
#include <stdio.h>

static const char *dir;
static int bad, checks;
#define OK(c, ...) do { checks++; if (!(c)) { bad++; printf("  RATE l.%d : ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static double peak, energy_l, energy_r;
static void run(uint32_t ms)
{
    uint32_t n = ms * FS / 1000u, i;
    peak = energy_l = energy_r = 0;
    while (n) {
        uint32_t m = n < 128u ? n : 128u;
        web_render(m);
        for (i = 0; i < m; i++) {
            double l = out_l[i], r = out_r[i], a = fabs(l) > fabs(r) ? fabs(l) : fabs(r);
            peak = a > peak ? a : peak;
            energy_l += l * l;
            energy_r += r * r;
        }
        n -= m;
    }
}
static void tap(uint32_t b) { web_buttons(1u << b); run(40); web_buttons(0); run(40); }
static void turn(uint32_t e, int32_t n) { int32_t i; for (i = 0; i < (n < 0 ? -n : n); i++) { web_enc(e, n < 0 ? -1 : 1); run(40); } }
static void shot(const char *name)
{
    char p[512];
    FILE *f;
    uint32_t i;
    if (!dir)
        return;
    snprintf(p, sizeof p, "%s/%s.ppm", dir, name);
    if (!(f = fopen(p, "wb")))
        return;
    fprintf(f, "P6 240 240 255\n");
    for (i = 0; i < 240u * 240u; i++) {
        uint32_t v = swap16(web_screen()[i]);
        uint8_t c[3] = {(uint8_t)((v >> 11) * 255 / 31), (uint8_t)((v >> 5 & 63) * 255 / 63), (uint8_t)((v & 31) * 255 / 31)};
        fwrite(c, 3, 1, f);
    }
    fclose(f);
}

static uint32_t i, k, n;

static void boot(void)
{
    web_nor_erase();
    web_boot();
    run(700);
    OK(S.page == PG_HOME && S.ti == 4 && S.tp == 0, "allumage : %d %d", S.ti, S.tp);
    for (i = 0; i < 4; i++)
        OK(trk[i].engine == (i == 3 ? ENGI_DRUM : ENGI_TOXIC), "moteur de la piste %u : %u", i, trk[i].engine);
    run(600);
    shot("00-accueil");
    tap(B_PLAY);
    run(1500);
    OK(song.playing && peak > .02, "PLAY : la boucle de demonstration sonne (%f)", peak);
    shot("00-accueil-joue");
}

/* le niveau, les bornes et le dessin de chaque preset */
static void test_algos(uint32_t from, uint32_t step)
{
    char t[64];
    uint64_t seen = 0;
    for (i = 0; i < TOX_N; i++) {                       /* le potard : chaque algo une fois, les familles d'un bloc, et retour au départ */
        uint32_t was = S.ti;
        int32_t r = tox_rank(S.ti);
        seen |= 1ull << S.ti;
        turn(EN_ALGO, 1);
        OK(S.ti == TOX_ORDER[(r + 1) % TOX_N], "ordre : %u apres %u", S.ti, was);
        turn(EN_ALGO, -1);
        OK(S.ti == was, "un cran en arriere : %u", S.ti);
        turn(EN_ALGO, 1);
    }
    OK(seen == (1ull << TOX_N) - 1u && S.ti == 4, "un tour : tous les algos, retour au depart (%u)", S.ti);
    for (i = 1, k = 1; i < TOX_N; i++)
        k += !str_eq(TOX_ALGOS[TOX_ORDER[i]].fam, TOX_ALGOS[TOX_ORDER[i - 1]].fam);
    OK(k == 4, "%u familles d'un bloc", k);
    run(2400);
    for (i = from; i < TOX_N; i += step) {
        uint32_t c;
        while (S.ti != i)
            turn(EN_ALGO, 1);
        OK(S.pop == POP_ALGO || i == 4, "pop-up de l'algo");
        if (i == 5)
            shot("03-popup-algo");
        run(2400);
        OK(S.pop == POP_NONE, "le pop-up s'en va");
        if (peak < .01)                                 /* une nappe : jusqu'a 3,4 s entre deux notes */
            run(3500);
        OK(peak > .01, "%s : silence (%f)", TOX_ALGOS[S.ti].name, peak);
        snprintf(t, sizeof t, "algo-%02u", S.ti + 1);
        shot(t);
        c = (uint32_t)tox_count(S.ti);
        for (k = 0; k < c; k++, n++) {
            turn(EN_PRESET, 1);
            run(1000);
            if (peak < .003)                            /* une boucle clairsemée : attendre la suite */
                run(3500);
            OK(peak > .003, "%s, %s : silence (%f)", TOX_ALGOS[S.ti].name, tox_pname(S.tp), peak);
        }
    }
    printf("  %u presets\n", n);
}
/* même ordre et mêmes champs que presets.h de la maquette */
static void test_liste(void)
{
    tox_pr_t r;
    for (i = 0; i < TOX_N; i++)
        for (k = 0; k < (uint32_t)tox_count(i); k++) {
            tox_find(i, (int32_t)k, &r);
            printf("%d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", r.alg, r.nat, r.wave, r.pidx, r.p[0], r.p[1], r.p[2], r.env, r.sw, r.sw < 0 ? 0 : r.to,
                   r.tr, r.loop, r.rev, TOX_GAIN[TOX_ALGOS[i].gain + k]);
        }
}

static void test_ui(void)
{
    /* chaque page : ses boutons, ses potards, SELECT ; les valeurs restent dans leurs bornes */
    {
        static const struct { uint8_t b, pg; const char *n; } P[] = {{B_SCL, PG_ALGO, "05-algo"}, {B_SCL, PG_MOD, "06-mod"}, {B_EDIT, PG_MIX, "07-mix"},
            {B_EDIT, PG_FILT, "08-filt"}, {B_ENV, PG_ENV, "09-env"}, {B_LFO, PG_LFO, "10-lfo"}, {B_FX, PG_FX, "11-fx"}, {B_FX, PG_SLICE, "12-slice"},
            {B_GLO, PG_PRST, "13-prst"}, {B_ARP, PG_ARP, "14-arp"}, {B_SEQ, PG_STEP, "15-step"}, {B_SEQ, PG_SEQ, "17-seq"},
            {B_SEQ, PG_PATT, "26-patt"}};
        for (i = 0; i < NELEM(P); i++) {
            tap(P[i].b);
            OK(S.page == P[i].pg, "%s : page %u", P[i].n, S.page);
            run(200);
            shot(P[i].n);
            for (k = 0; k < tox_items(S.page); k++) {
                uint32_t id = tox_item(S.page, k);
                int32_t was = tox_get(id), a, b;
                S.foc = (uint8_t)k;
                if (id == X_SNOTE || id == X_SLONG || id == X_SFLAG)
                    continue;
                tox_set(id, TX[id].hi);
                a = tox_get(id);
                run(60);
                tox_set(id, TX[id].lo);
                b = tox_get(id);
                run(60);
                OK(a >= TX[id].hi - 1 && b <= TX[id].lo + 1, "%s %s : %d .. %d", P[i].n, tox_label(id), b, a);
                OK(id != X_LEN || TT->p[P_SLEN] == 8, "LEN");
                tox_set(id, was);
                a = tox_get(id);
                OK(a == was || tox_abc(0) == -2, "%s %s : rendu %d, attendu %d", P[i].n, tox_label(id), a, was);
            }
        }
    }
    tox_load();

    /* LFO : chaque DEST, sur les 4 sortes de potards A B C (algo, ACID, FM, BITMASK) ; le reglage bouge dans le rendu, jamais dans l'interface */
    {
        static const uint8_t AL[4] = {4, 0, 1, 2};
        uint32_t a, d, home = S.ti;
        for (a = 0; a < 4u; a++) {
            S.page = PG_HOME;
            while (S.ti != AL[a])
                turn(EN_ALGO, 1);
            run(2400);
            S.page = PG_LFO;
            if (!song.playing)
                tap(B_PLAY);
            for (d = 0; d < NELEM(N_TLDEST); d++) {
                int16_t p0[P_COUNT];
                sfx_patch_t u0, r0;
                char t[24];
                tox_set(X_LDEPTH, 0);
                run(100);
                tox_set(X_LDEST, (int32_t)d);
                tox_set(X_LRATE, 90);
                tox_set(X_LDEPTH, 127);
                memcpy(p0, TT->p, sizeof p0);
                u0 = tox_pa;
                r0 = ((const sfx_part_t *)ENG_MEM(0))->pa;
                run(900);
                tox_value(X_LDEST, t);
                OK(!memcmp(p0, TT->p, sizeof p0) && !memcmp(&u0, &tox_pa, sizeof u0) && !memcmp(&r0, &((const sfx_part_t *)ENG_MEM(0))->pa, sizeof r0),
                   "LFO, algo %u, %s : les reglages ne sont pas rendus", AL[a], t);
                OK(peak > .003 && peak <= 1.0, "LFO, algo %u, %s : crete %f", AL[a], t, peak);
                OK(d < LD_A || (tox.lat != TOX_LNONE && tox_lf.y), "LFO, algo %u, %s : rien ne bouge", AL[a], t);
                if (d >= LD_A) {                        /* a la main : la valeur bougee, puis rendue */
                    uint32_t at = tox.lat;
                    const uint8_t *b = (const uint8_t *)&((const sfx_part_t *)ENG_MEM(0))->pa;
                    int32_t v0 = at < 0x100u ? TT->p[at] : b[at - 0x100u], v1, q, l0 = TT->lfo_val, y0 = tox_lf.y, m = 0;
                    for (q = -32767; q <= 32767; q += 65534) {
                        TT->lfo_val = q;
                        tox_lf.y = q;
                        tox_lfo_begin(TT);
                        v1 = at < 0x100u ? TT->p[at] : b[at - 0x100u];
                        m |= v1 != v0;
                        OK(v1 >= 0 && v1 <= tox.lhi, "LFO, %s : %d hors plage", t, v1);
                        tox_lfo_end(TT);
                        OK((at < 0x100u ? TT->p[at] : b[at - 0x100u]) == v0, "LFO, %s : pas rendu", t);
                    }
                    TT->lfo_val = l0;
                    tox_lf.y = y0;
                    OK(m, "LFO, algo %u, %s : la valeur ne bouge pas", AL[a], t);
                }
                if (!a) {
                    snprintf(t, sizeof t, "lfo-%02u", d);
                    shot(t);
                }
            }
        }
        tap(B_PLAY);
        while (S.ti != home) {
            S.page = PG_HOME;
            turn(EN_ALGO, 1);
        }
        run(2400);
    }
    tox_load();

    /* STEP : regler la note, la duree ou le FLAG d'un pas ne prend pas ALGORITHM, qui continue de choisir le pas ; SELECT garde son role */
    tap(B_SEQ);
    while (S.page != PG_STEP)
        tap(B_SEQ);
    S.cur = 0;
    turn(EN_ALGO, 3);
    OK(S.page == PG_STEP && S.cur == 3, "STEP : ALGORITHM va au pas %d", S.cur + 1);
    for (k = 1; k < 4u; k++) {
        int32_t note;
        turn(EN_K1 + k, 2);
        note = tox_get(X_SNOTE);
        turn(EN_ALGO, 1);
        OK(S.cur == (int32_t)(3 + k), "STEP : apres le potard %u, ALGORITHM va au pas %d", k + 1, S.cur + 1);
        turn(EN_ALGO, -1);
        OK(tox_get(X_SNOTE) == note, "STEP : ALGORITHM n'a pas change la note");
        turn(EN_K1, 1);
    }
    k = (uint32_t)S.cur;
    turn(EN_SELECT, 1);
    turn(EN_ALGO, 1);
    OK(S.foc == 1 && S.cur == (int32_t)k, "STEP : SELECT donne NOTE a ALGORITHM");
    tox_go(PG_HOME);
    S.edited = 0;                                       /* (la suite part de la boucle de demonstration) */
    tox_load();

    /* ARP n'a plus qu'une page ; les pistes 2 a 4 se taisent ; STOP ne laisse aucune note */
    tap(B_ARP);
    tap(B_ARP);
    OK(S.page == PG_ARP, "ARP, 2e appui : page %u", S.page);
    turn(EN_SELECT, 5);
    OK(S.page == PG_ARP, "SELECT reste sur ARP : page %u", S.page);
    for (i = 1; i < NTRK; i++)
        OK(trk[i].p[P_MUTE], "piste %u muette", i + 1);
    tap(B_HOME);
    if (!song.playing)                                  /* (changer CLOCK, plus haut, a arrete la lecture) */
        tap(B_PLAY);
    run(1500);
    OK(song.playing && peak > .02, "PLAY");
    tap(B_PLAY);
    run(3000);
    OK(!song.playing, "STOP");
    OK(peak < .5, "silence apres STOP");
    run(3000);
    for (i = 0, k = 0; i < NVOICE; i++)
        k += TT->v[i].gate;
    OK(!k, "aucune note tenue apres STOP");

    /* REC + PLAY relaches trop tot : rien n'est efface, que l'appui tombe sur une milliseconde paire ou impaire */
    for (i = 0; i < 8; i++) {
        run(101);
        web_buttons(1u << B_REC | 1u << B_PLAY);
        run(300);
        OK(!S.edited && S.clr_t, "CLEAR trop tot, essai %u", i);
        web_buttons(0);
        run(100);
        OK(!S.edited && !song.rec && !song.playing, "CLEAR annule, essai %u", i);
    }

    /* REC a l'arret : les notes vont dans les pas */
    web_buttons(1u << B_REC | 1u << B_PLAY);
    run(500);
    shot("18-popup-clear");
    OK(!S.edited, "CLEAR attend 1 s");
    run(700);
    web_buttons(0);
    run(100);
    for (i = 0, k = 0; i < NSTEP; i++)
        k += (uint32_t)tox_note_at(i);
    OK(!k && S.edited && !song.playing && !song.rec, "CLEAR");
    run(1200);
    tap(B_SEQ);
    tap(B_REC);
    S.cur = 0;
    for (i = 0; i < 4; i++) {
        web_keys(1u << (7 + i));
        run(60);
        web_keys(0);
        run(60);
    }
    OK(tox_note_at(0) && tox_note_at(3) && !tox_note_at(4) && TT->step[0].note[0] == 60 && S.cur == 4, "REC pas a pas : %d, %d",
       TT->step[0].note[0], S.cur);
    tap(B_REC);
    S.cur = 0;
    tox_set(X_SLONG, 8);
    OK(tox_get(X_SLONG) == 1, "LONG s'arrete a la note suivante");
    S.cur = 3;
    tox_set(X_SLONG, 8);
    OK(tox_get(X_SLONG) == 8, "LONG %d", tox_get(X_SLONG));
    tox_set(X_SLONG, 4);
    OK(tox_get(X_SLONG) == 4, "LONG %d", tox_get(X_SLONG));
    tox_set(X_SFLAG, 3);
    run(100);
    shot("15-step-notes");

    /* REC seul : tenu 2 s il efface ; lache avant, ou une touche jouee pendant, il n'efface rien */
    k = song.rec;
    web_buttons(1u << B_REC);
    run(1500);
    OK(S.pop == POP_CLEAR && tox_note_at(0), "REC tenu 1,5 s : le pop-up, rien d'efface");
    shot("18-popup-clear-rec");
    web_buttons(0);
    run(100);
    OK(tox_note_at(0) && S.pop == POP_NONE && song.rec == k, "REC lache avant 2 s : rien");
    web_buttons(1u << B_REC);
    run(1000);
    web_keys(1u << 9);
    run(1500);
    web_keys(0);
    web_buttons(0);
    run(100);
    OK(tox_note_at(0), "une touche jouee avec REC tenu : rien d'efface");
    web_buttons(1u << B_REC);
    run(300);
    web_buttons(0);
    run(60);
    OK(song.rec != k && tox_note_at(0), "REC court : arme ou desarme");
    tap(B_REC);
    web_buttons(1u << B_REC);
    run(2200);
    for (i = 0, n = 0; i < NSTEP; i++)
        n += (uint32_t)tox_note_at(i);
    OK(!n && S.edited, "REC tenu 2 s : efface (%u notes)", n);
    run(3000);
    web_buttons(0);
    run(100);
    OK(song.rec == k, "REC tenu 2 s : l'enregistrement ne change pas");
    n = 0;
    run(1200);

    /* REC en jouant ; TRANSPOSE n'est pas compte deux fois */
    web_buttons(1u << B_OCTUP);
    run(50);
    web_enc(EN_ALGO, 5);
    run(100);
    shot("19-popup-transpose");
    web_buttons(0);
    run(50);
    OK(TT->p[P_TRANS] == 5 && song.octave == 0, "OCT tenu : TRANSPOSE %d, octave %d", TT->p[P_TRANS], song.octave);
    tox_clear();
    tap(B_REC);
    tap(B_PLAY);
    run(300);
    web_keys(1u << 7);
    run(150);
    k = 0;
    for (i = 0; i < NVOICE; i++)
        k |= TT->v[i].active && TT->v[i].note == 65;
    OK(k, "la touche joue do + 5");
    web_keys(0);
    run(100);
    for (i = 0, k = 0; i < NSTEP; i++)
        if (tox_note_at(i))
            k = TT->step[i].note[0];
    OK(k == 60, "la boucle retient do (%u)", k);
    shot("16-step-rec");
    tap(B_REC);
    tap(B_PLAY);

    /* EDIT tenu + touche noire : la page, sans note */
    web_buttons(1u << B_EDIT);
    run(40);
    web_keys(1u << 1);                                  /* fa# : la 1re touche noire, OP1 */
    run(60);
    web_keys(0);
    run(40);
    web_buttons(0);
    run(40);
    OK(S.page == PG_ALGO, "EDIT + OP1 : page %d", S.page);

    /* HOME tenu ; SAVE ; octaves */
    web_buttons(1u << B_HOME);
    run(900);
    OK(S.pop == POP_INFO, "HOME tenu");
    shot("21-info");
    web_buttons(0);
    run(60);
    OK(S.pop == POP_NONE, "HOME relache");
    tap(B_SAVE);
    shot("22-save");
    tap(B_OCTUP);
    OK(song.octave == 1, "OCT+");
    tap(B_OCTDN);

    /* RATIO (FM) et MASQUE (BITMASK) : un cran lent = une valeur, dans les deux sens, jusqu'aux bouts */
    for (n = 0; n < 2; n++) {
        uint32_t nat = n ? 4 : 2, top = n ? 31 : 15;
        tap(B_HOME);
        while (TOX_ALGOS[S.ti].nat != nat)
            turn(EN_ALGO, 1);
        tap(B_SCL);
        OK(S.page == PG_ALGO, "page ALGO");
        turn(EN_K1, -40);
        OK(tox_pa.ratio == 0, "%s : bas, %d", TOX_ALGOS[S.ti].name, tox_pa.ratio);
        for (i = 1; i <= top; i++) {
            turn(EN_K1, 1);
            run(60);
            OK(tox_pa.ratio == i && sfx_patch_ui[0].ratio == i, "%s : cran %u, valeur %d", TOX_ALGOS[S.ti].name, i, tox_pa.ratio);
        }
        turn(EN_K1, 3);
        OK(tox_pa.ratio == top, "%s : haut, %d", TOX_ALGOS[S.ti].name, tox_pa.ratio);
        turn(EN_K1, -1);
        OK(tox_pa.ratio == top - 1, "%s : un cran en arriere, %d", TOX_ALGOS[S.ti].name, tox_pa.ratio);
        shot(n ? "24-bitmask" : "24-fm");
    }
    n = 0;

    /* l'horloge : USB (1) puis TRS (2) a 120 BPM ; l'autre entree est ignoree ; sans horloge, un message */
    if (song.playing)
        tap(B_PLAY);
    tox_go(PG_SEQ);
    for (k = 1; k <= 2; k++) {
        S.foc = 4;
        turn(EN_ALGO, 1);
        OK(song.g[G_CLOCK] == (int32_t)k, "CLOCK %d", song.g[G_CLOCK]);
        midi_enqueue(0xFu | 0xFAu << 8, 3 - k);
        run(60);
        OK(!song.playing, "le START de l'autre entree est ignore");
        midi_enqueue(0xFu | 0xFAu << 8, k);
        /* le tempo se mesure sur 6 impulsions (125 ms) et la simulation livre le MIDI par blocs de 2,9 ms : une mesure seule vaut 120 +- 3 selon
         * le calage ; leur moyenne, elle, doit etre juste */
        uint32_t sum = 0, cnt = 0, lo = 999, hi = 0;
        for (i = 0; i < 96; i++) {                      /* 4 temps : 24 impulsions de 20,83 ms par temps */
            midi_enqueue(0xFu | 0xF8u << 8, k);
            run(i % 6 ? 21 : 20);
            if (i >= 12 && i % 6 == 3) {
                uint32_t b = (uint32_t)song.g[G_BPM];
                sum += b;
                cnt++;
                lo = b < lo ? b : lo;
                hi = b > hi ? b : hi;
            }
        }
        OK(song.playing && lo >= 117 && hi <= 123 && sum >= 119 * cnt && sum <= 121 * cnt, "horloge %u : %u a %u BPM, moyenne %.1f, joue %d", k, lo, hi,
           (double)sum / cnt, song.playing);
        printf("  horloge %u : %u a %u BPM, moyenne %.1f\n", k, lo, hi, (double)sum / cnt);
        OK(TT->seq_idx % 16u <= 1u || TT->seq_idx % 16u == 15u, "4 temps = 16 pas : %u", TT->seq_idx);
        lo = (uint32_t)song.g[G_BPM];
        turn(EN_K1, 5);
        OK((uint32_t)song.g[G_BPM] == lo, "BPM ne se regle pas a la main");
        run(1100);                                      /* plus rien n'arrive */
        OK(!song.playing && !clock_lost && S.pop == POP_MSG, "horloge perdue");
        shot("25-horloge-perdue");
        run(2000);
        shot("25-horloge");
        midi_enqueue(0xFu | 0xFAu << 8, k);
        run(60);
        OK(song.playing, "START");
        midi_enqueue(0xFu | 0xFCu << 8, k);
        run(60);
        OK(!song.playing, "STOP");
        if (k == 1) {
            tap(B_HOME);
            run(300);
            shot("25-accueil-usb");
            tox_go(PG_SEQ);
        }
    }
    S.foc = 4;
    turn(EN_ALGO, -2);
    OK(!song.g[G_CLOCK], "CLOCK INT");
    turn(EN_K1, 2);
    tap(B_PLAY);
    run(1500);
    OK(song.playing, "horloge interne : PLAY");
    tap(B_PLAY);
    S.foc = 4;
    turn(EN_ALGO, 1);                                   /* (USB : doit revenir apres l'extinction) */

    /* eteindre, rallumer : l'algo (le dernier de la liste), le preset et la boucle reviennent */
    tap(B_HOME);
    while (S.ti != 33)
        turn(EN_ALGO, 1);
    turn(EN_PRESET, 2);
    if (song.playing)
        tap(B_PLAY);
    run(15000);
    {
        uint32_t ti = S.ti, tp = (uint32_t)S.tp;
        sfx_patch_t pa = tox_pa;
        static step_t loop[NSTEP];
        memcpy(loop, TT->step, sizeof loop);
        tox_adopt();                                    /* depuis les pistes */
        OK(S.ti == ti && (uint32_t)S.tp == tp && S.edited, "reprise : %d/%u %d/%u", S.ti, ti, S.tp, tp);
        OK(!memcmp(&pa, &tox_pa, sizeof pa), "le meme son");
        OK(web_flash_writes > 0, "l'autosave a ecrit");
        memset(trk, 0, sizeof trk);                     /* la RAM perdue : autosave_boot relit la flash */
        S.ti = 0;
        felucca_init();
        autosave_boot(1);
        tox_boot();
        OK(S.ti == ti && (uint32_t)S.tp == tp && !memcmp(loop, TT->step, sizeof loop), "rallumage : %d/%u %d/%u, la boucle", S.ti, ti, S.tp, tp);
        OK(song.g[G_CLOCK] == 1, "rallumage : horloge %d", song.g[G_CLOCK]);
        run(500);
        shot("23-rallumage");
        /* une session de la 1.0 : une composition (1 a 7) dans le preset de la piste 3, les pistes 2 et 4 audibles */
        trk[2].preset = 5;
        trk[2].p[P_E0] = 40;
        trk[1].preset = 12;
        trk[0].preset = 2;
        trk[1].p[P_MUTE] = trk[3].p[P_MUTE] = 0;
        S.edited = 0;
        tox_adopt();
        OK(S.ti == 12 && S.tp == 2 && S.edited && !memcmp(loop, TT->step, sizeof loop), "session 1.0 : %d %d, la boucle", S.ti, S.tp);
        OK(trk[1].p[P_MUTE] && trk[2].p[P_MUTE] && trk[3].p[P_MUTE], "session 1.0 : seule la piste 1 joue");
    }
}

/* ---------------------------------------------------------------- les 16 patterns (tox_patt.c, tox_play.c) */
static void hold(uint32_t b, uint32_t ms) { web_buttons(1u << b); run(ms); web_buttons(0); run(60); }
static void seq_key(uint32_t key)                       /* SEQ tenu + la touche */
{
    web_buttons(1u << B_SEQ);
    run(60);
    web_keys(1u << key);
    run(60);
    web_keys(0);
    run(60);
    web_buttons(0);
    run(60);
}
static void wait_step(uint32_t st)                      /* jusqu'a ce que ce pas commence */
{
    uint32_t g = 0;
    while (TT->seq_idx == st && g++ < 4000u) run(3);
    while (TT->seq_idx != st && g++ < 8000u) run(3);
}
/* les memes pas, champ par champ : step_clear laisse les anciennes notes dans un pas vide, qui ne joue rien */
static int same_steps(const step_t *a, const step_t *b)
{
    uint32_t j, q;
    for (j = 0; j < NSTEP; j++) {
        if (a[j].time != b[j].time || a[j].n != b[j].n || a[j].flags != b[j].flags || a[j].vel != b[j].vel || a[j].hit != b[j].hit ||
            a[j].probability != b[j].probability) {
            printf("  pas %u : time %u/%u n %u/%u flags %u/%u vel %u/%u\n", j + 1, a[j].time, b[j].time, a[j].n, b[j].n, a[j].flags, b[j].flags, a[j].vel, b[j].vel);
            return 0;
        }
        for (q = 0; q < a[j].n; q++)
            if (a[j].note[q] != b[j].note[q])
                return 0;
    }
    return 1;
}
static void test_patterns(void)
{
    static step_t s1[NSTEP], s2[NSTEP];
    static int16_t p1[P_COUNT], p2[P_COUNT];
    sfx_patch_t a1, a2;
    uint32_t t1, t2, was, g;
    int16_t dep1;
    if (song.playing)
        tap(B_PLAY);
    tap(B_SAVE);
    OK(S.page == PG_PATT && !tox_pats[0].used, "SAVE court : PATT, rien d'enregistre");
    OK(!tox_pat_dirty(), "la boucle de demonstration ne se perd pas");
    OK(!tox_nx.bpm_on && tox_nx.snd && !tox_nx.now, "au depart : SON CHANGE, TEMPO GARDE, DEPART FIN");
    tox_go(PG_FILT);

    /* pattern 1 : un accord de 4 notes, un son retouche, 16 pas */
    tox_set(X_CUT, 33); tox_set(X_BPM, 150); tox_set(X_LEN, 1); tox_set(X_SWING, 20); tox_set(X_GATE, 60);
    tox_set(X_LDEST, 7); tox_set(X_LDEPTH, 44); tox_set(X_CRUSH, 60); tox_set(X_SLMODE, 1); tox_set(X_ATK, 9);
    TT->p[P_TRANS] = -3;
    tox_clear();
    TT->step[0] = (step_t){{60, 63, 67, 72}, 4, ST_NOTE, SF_ACCENT, 101, 0, 0, 0};
    TT->step[4] = (step_t){{62, 0, 0, 0}, 1, ST_NOTE, SF_SLIDE, 90, 0, 0, 0};
    TT->step[5].time = ST_TIE;
    OK(tox_pat_dirty(), "des notes pas sauvees");
    hold(B_SAVE, 600);
    OK(!tox_pats[0].used && S.page == PG_FILT && S.pop == POP_NONE, "SAVE lache trop tot : rien");
    web_buttons(1u << B_SAVE);
    run(600);
    OK(S.pop == POP_SAVE, "SAVE tenu : la barre");
    shot("27-popup-save");
    run(600);
    web_buttons(0);
    run(60);
    OK(tox_pats[0].used && S.pcur == 0 && S.page == PG_FILT && !tox_pat_dirty(), "SAVE tenu 1 s : enregistre");
    memcpy(s1, TT->step, sizeof s1); memcpy(p1, TT->p, sizeof p1); a1 = tox_pa; t1 = S.ti; dep1 = S.ldep;
    tox_set(X_CUT, 34);
    OK(!tox_pat_dirty(), "un son retouche n'arrete pas le jeu");

    /* pattern 2 : autre algo, 8 pas */
    tap(B_HOME);
    turn(EN_ALGO, 5);
    run(2400);
    tox_set(X_CUT, 90); tox_set(X_BPM, 120); tox_set(X_LEN, 0);
    TT->p[P_TRANS] = 0;
    tox_clear();
    TT->step[2] = (step_t){{50, 0, 0, 0}, 1, ST_NOTE, 0, 100, 0, 0, 0};
    tap(B_SAVE);
    turn(EN_ALGO, 1);
    OK(S.psel == 1 && S.pcur == 0, "ALGORITHM choisit la case %u", S.psel + 1);
    hold(B_SAVE, 1200);
    OK(tox_pats[1].used && S.pcur == 1, "SAVE sur PATT : dans la case choisie");
    memcpy(s2, TT->step, sizeof s2); memcpy(p2, TT->p, sizeof p2); a2 = tox_pa; t2 = S.ti;
    OK(t1 != t2, "deux algos");
    run(1200);
    shot("26-patt-deux");

    /* a l'arret : PLAY lance tout de suite, et tout revient */
    turn(EN_K1, -1);
    tap(B_PLAY);
    run(100);
    OK(S.pcur == 0 && song.playing && S.ti == t1, "PLAY : pattern %u, algo %u", S.pcur + 1, S.ti);
    OK(same_steps(s1, TT->step), "les 64 pas, l'accord compris");
    OK(!memcmp(&a1, &tox_pa, sizeof a1) && S.ldep == dep1 && S.ldst == 7 && S.crush == 60, "le son retouche");
    for (i = 0, k = 0; i < P_COUNT; i++)
        k += p1[i] != TT->p[i];
    OK(!k, "%u reglages de la piste differents", k);
    OK(song.g[G_BPM] == 120, "TEMPO sur GARDE : %d", song.g[G_BPM]);
    for (i = 0, g = 0; i < 700u; i++) {                 /* l'accord sonne vraiment a 4 voix */
        uint32_t v = 0, q;
        run(3);
        for (q = 0; q < NVOICE; q++)
            v += TT->v[q].active && TT->v[q].gate;
        g = v > g ? v : g;
    }
    OK(g == 4, "l'accord : %u voix", g);

    /* FIN : le suivant attend le pas 1 */
    wait_step(3);
    turn(EN_K1, 1);
    tap(B_PLAY);
    OK(tox_nx.next == 2 && S.pcur == 0, "il attend");
    shot("28-patt-suivant");
    for (was = TT->seq_idx, g = 0; S.pcur == 0 && g++ < 4000u; run(3))
        was = TT->p[P_SLEN] == 16 ? TT->seq_idx : was;
    OK(was == 15 && TT->seq_idx == 0 && S.ti == t2 && song.playing, "FIN : apres le pas %u, au pas %u", was + 1, TT->seq_idx + 1);
    for (i = 0, k = 0; i < P_COUNT; i++)
        k += p2[i] != TT->p[i];
    OK(!k && same_steps(s2, TT->step) && !memcmp(&a2, &tox_pa, sizeof a2), "tout le pattern 2 (%u)", k);
    run(2000);
    OK(S.ti == t2 && S.pcur == 1, "il reste");

    /* DIRECT, SON sur GARDE, TEMPO sur CHANGE, par SEQ + touche depuis une autre page */
    tox_set(X_PDEP, 1); tox_set(X_PSON, 0); tox_set(X_PTEMPO, 1);
    tox_go(PG_MIX);
    wait_step(4);
    seq_key(0);
    OK(S.page == PG_MIX && (S.pcur == 0 || tox_nx.next == 1), "SEQ + touche, page %u", S.page);
    for (g = 0; S.pcur == 1 && g++ < 1000u; run(3))
        ;
    OK(TT->seq_idx >= 5 && TT->seq_idx <= 7, "DIRECT : au pas %u", TT->seq_idx + 1);
    OK(S.ti == t2 && !memcmp(&a2, &tox_pa, sizeof a2) && song.g[G_BPM] == 150 && same_steps(s1, TT->step), "GARDE le son, CHANGE le tempo");
    run(1500);

    /* PAS SAUVE, puis le meme geste ; relancer annule ; case vide ; STOP oublie celui qui attend */
    tox_set(X_PDEP, 0); tox_set(X_PSON, 1);
    S.cur = 9;
    tox_set(X_SNOTE, 70);
    seq_key(1);
    OK(S.pop == POP_UNSAVED && !tox_nx.next, "PAS SAUVE");
    shot("29-popup-pas-sauve");
    wait_step(1);
    seq_key(1);
    OK(tox_nx.next == 2, "meme touche : lance quand meme");
    seq_key(1);
    OK(!tox_nx.next && S.pcur == 0, "encore : annule");
    seq_key(9);
    OK(!tox_nx.next && S.pop == POP_MSG, "case vide");
    wait_step(1);
    seq_key(1);
    seq_key(1);
    OK(tox_nx.next == 2, "il attend");
    tox_go(PG_MIX);
    tap(B_PLAY);
    run(100);
    OK(!song.playing && !tox_nx.next && S.pcur == 0, "STOP l'oublie");
    run(1500);

    /* SAVE hors de PATT : le pattern en cours, meme si PATT montrait une autre case */
    tox_go(PG_PATT);
    turn(EN_K1, 6);
    tox_go(PG_MIX);
    hold(B_SAVE, 1200);
    OK(!tox_pats[6].used && !tox_pat_dirty() && S.pcur == 0, "SAVE hors de PATT");
    run(1200);
    /* REC tenu 3 s sur PATT : efface le pattern choisi, jamais les notes de la boucle */
    {
        static step_t s0[NSTEP];
        uint32_t rec0 = song.rec;
        memcpy(s0, TT->step, sizeof s0);
        tox_go(PG_PATT);
        turn(EN_K1, 1);
        hold(B_REC, 2700);
        OK(tox_pats[1].used && S.pop == POP_NONE && song.rec == rec0, "REC lache avant 3 s : rien");
        web_buttons(1u << B_REC);
        run(2000);
        OK(S.pop == POP_CLEAR && S.clr_pat == 2, "la barre");
        shot("33-popup-effacer");
        turn(EN_K1, 1);
        run(2000);
        web_buttons(0);
        run(60);
        OK(tox_pats[1].used && !tox_pats[2].used && S.pop == POP_NONE, "une autre case choisie pendant l'appui : annule");
        web_buttons(1u << B_REC);
        run(800);
        OK(S.pop == POP_MSG && !strcmp(S.msg, "PATTERN 03 VIDE"), "case libre : %s", S.msg);
        run(3000);
        web_buttons(0);
        run(60);
        OK(same_steps(s0, TT->step) && song.rec == rec0, "case libre : les notes restent");
        turn(EN_K1, -1);
        hold(B_REC, 3200);
        OK(!tox_pats[1].used && tox_pats[0].used && !strncmp(S.msg, "EFFACE 02", 9), "REC tenu 3 s : %s", S.msg);
        OK(same_steps(s0, TT->step) && S.pcur == 0 && song.rec == rec0, "la boucle en cours reste");
        shot("34-patt-efface");
        run(1200);
        /* il attendait son tour : il n'arrive pas */
        tox_pat_save(1);
        S.pcur = 0;
        tox_go(PG_PATT);
        tap(B_PLAY);
        wait_step(1);
        turn(EN_K1, 1);
        tox_pat_arm(1);
        tox_pat_erase(1);
        run(5000);
        OK(S.pcur == 0 && song.playing && !tox_nx.next && !tox_pats[1].used, "celui qui attendait est annule");
        /* celui en cours : sa boucle joue toujours, et en lancer un autre ne demande rien */
        tox_pat_save(1);
        S.pcur = 0;
        turn(EN_K1, -1);
        hold(B_REC, 3200);
        OK(!tox_pats[0].used && song.playing && same_steps(s0, TT->step) && !tox_pat_dirty(), "le pattern en cours : libre, il joue encore");
        S.cur = 9;
        tox_set(X_SNOTE, 71);
        OK(tox_pat_dirty(), "des notes changees apres l'effacement : pas sauvees");
        tox_set(X_SNOTE, s0[9].note[0]);
        tap(B_PLAY);
        memcpy(TT->step, s0, sizeof s0);
        tox_pat_save(0);
        run(1200);
    }
    /* SEQ court fait toujours le tour ; ses touches ne sonnent pas */
    tap(B_SEQ);
    OK(S.page == PG_STEP, "SEQ court : page %u", S.page);
    web_buttons(1u << B_SEQ);
    run(50);
    web_keys(1u << 20);
    run(60);
    for (i = 0, k = 0; i < NVOICE; i++)
        k += TT->v[i].gate;
    web_keys(0);
    run(40);
    web_buttons(0);
    run(60);
    OK(!k && S.page == PG_STEP, "SEQ + une touche au-dela de 16 : rien");

    /* les 16 cases, lancees vite les unes apres les autres */
    tox_set(X_PDEP, 1);
    for (i = 0; i < TOX_NPAT; i++) {
        S.ti = (uint8_t)(i * 2u % TOX_N);
        S.tp = 0;
        S.edited = 0;
        tox_load();
        tox_pat_save(i);
    }
    tap(B_PLAY);
    for (i = 0; i < 48; i++) {
        k = i * 7u % TOX_NPAT;
        if (k == S.pcur)
            continue;
        seq_key(k);
        for (g = 0; S.pcur != k && g++ < 400u; run(3))
            ;
        OK(S.pcur == k && S.ti == k * 2u % TOX_N && peak <= 1.0, "enchainement : %u, algo %u", S.pcur, S.ti);
    }
    tap(B_PLAY);
    run(1500);
    for (i = 0, k = 0; i < NVOICE; i++)
        k += TT->v[i].gate;
    OK(!k, "aucune note tenue");
    memset(tox_pats, 0, sizeof tox_pats);
    S.pcur = S.psel = 0;
}

/* ---------------------------------------------------------------- les patterns en flash (tox_patt.c, storage.c) */
static void rallume(void)                               /* la RAM perdue, la flash reste : main.c, de persist_boot a tox_boot */
{
    memset(trk, 0, sizeof trk);
    memset(tox_pats, 0x5A, sizeof tox_pats);
    memset(proj_slot, 0, sizeof proj_slot);
    memset(&S, 0, sizeof S);
    song.playing = 0;
    persist_boot();
    felucca_init();
    autosave_boot(1);
    tox_boot();
    song.g[G_CLOCK] = 0;                                /* (test_ui finit sur l'horloge USB : l'autosave la rend) */
    run(60);
}
static uint32_t nor_sum(uint32_t a, uint32_t n) { return st_crc32(web_nor() + a, n); }
static void faux_projet(uint32_t slot, uint32_t copy, uint32_t seq)    /* un projet Felucca deja la */
{
    st_hdr_t h = {ST_MAGIC, (uint16_t)(OBJ_PROJECT0 + slot), (uint16_t)copy, seq, 3000, 0, {~0u, ~0u}, 0};
    uint8_t *p = web_nor() + st_sector(OBJ_PROJECT0 + slot, copy);
    memset(p + ST_PAYLOAD_OFF, 0xA5, 3000);
    h.crc = st_crc32(p + ST_PAYLOAD_OFF, 3000);
    h.hcrc = st_crc32(&h, sizeof h - 4u);
    memcpy(p, &h, sizeof h);
}
static void test_flash(void)
{
    static tox_pat_t keep[TOX_NPAT];
    static uint8_t before[0x100000];
    uint32_t w, base = 0x9B000, seq0, cut;
    int cur;
    st_hdr_t h;
    sfx_patch_t pa;
    if (song.playing)
        tap(B_PLAY);
    run(3000);
    /* un projet Felucca est la : rien n'est touche tant qu'aucun pattern n'est enregistre, et il ne passe pas pour des patterns */
    faux_projet(2, 0, 7);
    faux_projet(2, 1, 8);
    faux_projet(3, 0, 3);
    w = nor_sum(base, 0x4000);
    rallume();
    run(15000);
    OK(nor_sum(base, 0x4000) == w && !tox_pats[0].used && !tox_pats[15].used, "projets Felucca 3 et 4 : intacts, 16 cases libres");

    /* enregistrer en jouant : rien en flash avant STOP, puis une seule ecriture par objet */
    memcpy(before, web_nor(), sizeof before);
    tox_go(PG_PATT);
    tap(B_PLAY);
    run(500);
    S.cur = 3;
    tox_set(X_SNOTE, 71);
    tox_add_note(3, 75);
    tox_set(X_CUT, 33);
    tox_set(X_LDEST, 5);
    tox_set(X_LDEPTH, 60);
    hold(B_SAVE, 1200);
    OK(tox_pat_wait(0) == TW_STOP && !strcmp(S.msg, "SAUVE 01 AU STOP"), "SAVE en jouant : %s", S.msg);
    shot("30-popup-au-stop");
    run(1500);
    shot("31-patt-au-stop");
    run(6000);
    OK(nor_sum(base, 0x4000) == w && tox_ps.pend == 1, "rien en flash pendant que ca joue");
    tap(B_PLAY);
    for (k = 0; tox_ps.pend && k++ < 400u; run(50))
        OK(nor_sum(base, 0x4000) == w, "pas d'ecriture avant que tout se taise");
    OK(!tox_ps.pend && !tox_pat_wait(0) && nor_sum(base, 0x4000) != w, "a l'arret : ecrit");
    OK(nor_sum(0x9D000, 0x2000) == st_crc32(before + 0x9D000, 0x2000), "l'autre objet n'a pas bouge");
    OK(!strcmp(S.msg, "PATTERNS GARDES"), "message : %s", S.msg);
    OK(!memcmp(web_nor() + 0x97000, before + 0x97000, 0x4000) && !memcmp(web_nor() + 0x9F000, before + 0x9F000, 0x46000),
       "projets 1 et 2, echantillons, presets : intacts");
    w = nor_sum(base, 0x4000);
    hold(B_SAVE, 1200);
    run(6000);
    OK(nor_sum(base, 0x4000) == w && !tox_ps.pend, "le meme pattern enregistre deux fois : pas de deuxieme ecriture");

    /* une boucle et un son differents en 12 (l'autre objet), puis l'extinction */
    turn(EN_K1, 11);
    turn(EN_PRESET, 2);
    S.cur = 6;
    tox_set(X_SNOTE, 48);
    tox_set(X_RESO, 99);
    tox_set(X_BPM, 151);
    hold(B_SAVE, 1200);
    OK(S.pcur == 11, "pattern 12 : %u", S.pcur + 1);
    run(75000);                                         /* (l'autosave, qui rend la boucle en cours : une fois par minute au plus) */
    OK(!tox_ps.pend, "ecrit");
    pa = tox_pa;
    memcpy(keep, tox_pats, sizeof keep);
    rallume();
    OK(!memcmp(keep, tox_pats, sizeof keep) && tox_pats[0].used && tox_pats[11].used && !tox_pats[1].used, "rallumage : les 16 cases");
    OK(S.pcur == 11 && S.psel == 11 && !tox_pat_dirty() && !memcmp(&pa, &tox_pa, sizeof pa) && tox_get(X_RESO) == 99,
       "rallumage : le pattern 12 en cours, avec son son retouche (%u, RESO %d)", S.pcur + 1, tox_get(X_RESO));
    tox_go(PG_PATT);
    S.psel = 0;
    tap(B_PLAY);
    run(4500);
    OK(S.pcur == 0 && song.playing && TT->step[3].n == 2 && TT->step[3].note[1] == 75 && tox_get(X_CUT) == 33 && S.ldst == 5 && S.ldep == 60,
       "rallumage : le pattern 01 se lance (%u)", S.pcur + 1);
    tap(B_PLAY);
    run(3000);

    /* un pattern efface reste efface apres l'extinction, son voisin reste */
    tox_pat_save(2);
    run(6000);
    S.pcur = 0;
    rallume();
    OK(tox_pats[0].used && tox_pats[2].used, "avant : 01 et 03");
    tox_go(PG_PATT);
    turn(EN_K1, (int)2 - (int)S.psel);
    hold(B_REC, 3200);
    OK(!tox_pats[2].used && tox_ps.pend == 4u, "efface, pas encore en flash");
    run(6000);
    OK(!tox_ps.pend, "ecrit");
    rallume();
    OK(tox_pats[0].used && !tox_pats[2].used && tox_pats[11].used, "rallumage : 03 reste libre");

    /* des notes, SAVE, puis l'extinction des PATTERNS GARDES : l'autosave (60 s) rend encore la boucle d'avant. PLAY lance le pattern choisi du
     * premier coup : ce qui revient a l'allumage n'est pas « pas sauve » */
    S.pcur = 0;
    S.cur = 12;
    tox_set(X_SNOTE, 50);
    run(75000);
    tox_set(X_SNOTE, 52);
    hold(B_SAVE, 1200);
    for (k = 0; tox_ps.pend && k++ < 400u; run(50))
        ;
    rallume();
    OK(S.pcur == 1 && S.edited && tox_note_at(12) && TT->step[12].note[0] == 50, "l'autosave est en retard (pattern %u)", S.pcur + 1);
    OK(!tox_pat_dirty(), "rallumage : rien n'est « pas sauve »");
    tox_go(PG_PATT);
    run(100);
    shot("32-patt-rallumage");
    turn(EN_K1, -1);
    tap(B_PLAY);
    run(100);
    OK(S.pcur == 0 && song.playing && S.pop != POP_UNSAVED && TT->step[12].note[0] == 52, "rallumage : PLAY lance du premier coup (%u, joue %u, pop %u, note %u)", S.pcur + 1, song.playing, S.pop, TT->step[12].note[0]);
    tap(B_PLAY);
    run(3000);
    S.cur = 12;
    tox_set(X_SNOTE, 50);
    run(75000);
    rallume();
    tox_set(X_SNOTE, 51);
    OK(tox_pat_dirty(), "des notes changees depuis l'allumage : pas sauvees");

    /* une boucle qui n'est a aucun pattern : la premiere case libre, SAVE n'ecrase rien */
    S.cur = 9;
    tox_set(X_SNOTE, 90);
    run(75000);
    rallume();
    OK(S.pcur == 1 && tox_note_at(9), "boucle inconnue : case libre 02 (%u)", S.pcur + 1);

    /* la coupure de courant pendant l'ecriture : a chaque etape, l'ancienne version reste */
    memcpy(keep, tox_pats, sizeof keep);
    cur = st_current(OBJ_PATT0, &h);
    seq0 = h.seq;
    memcpy(before, web_nor(), sizeof before);
    OK(cur >= 0, "copie en cours : %d", cur);
    tox_pat_save(1);
    run(8000);
    OK(!tox_ps.pend && st_current(OBJ_PATT0, &h) == !cur && h.seq == seq0 + 1u, "la nouvelle version va dans l'autre copie");
    {
        static uint8_t full[ST_SECTOR];
        uint32_t s = st_sector(OBJ_PATT0, (uint32_t)!cur);
        memcpy(full, web_nor() + s, sizeof full);
        for (cut = 0; cut <= ST_SECTOR; cut += 256) {   /* secteur efface, puis les pages 1, 2, ... ; l'en-tete manque ou est a moitie ecrit */
            memset(web_nor() + s, 0xFF, ST_SECTOR);
            if (cut > 256)
                memcpy(web_nor() + s + 256, full + 256, cut - 256);
            if (cut == ST_SECTOR)
                memcpy(web_nor() + s, full, 16);
            tox_pat_boot();
            OK(!memcmp(keep, tox_pats, sizeof keep), "coupure apres %u octets : l'ancienne version", cut);
        }
        memcpy(web_nor() + s, full, sizeof full);
        tox_pat_boot();
        OK(tox_pats[1].used, "ecriture complete : la nouvelle version");
        web_nor()[s + 700] ^= 1;                        /* un bit abime */
        tox_pat_boot();
        OK(!memcmp(keep, tox_pats, sizeof keep), "un bit abime : l'ancienne version");
    }

    /* un projet de Felucca ne peut plus aller la */
    w = nor_sum(base, 0x4000);
    OK(st_save(OBJ_PROJECT0 + 2, keep, 100) && st_save(OBJ_PROJECT0 + 3, keep, 100) && !st_save(OBJ_PROJECT0 + 2, keep, 0) &&
       project_save(2) == 2 && nor_sum(base, 0x4000) == w, "projets 3 et 4 : refuses, les patterns restent");
    OK(!st_save(OBJ_PROJECT0 + 1, keep, 100), "le projet 2 s'enregistre toujours");
    memset(web_nor() + 0x99000, 0xFF, 0x2000);

    /* un format ou un algo inconnu : case libre, les autres restent */
    memcpy(keep, tox_pats, sizeof keep);
    keep[2] = keep[3] = keep[0];
    keep[2].used = 2;
    keep[3].ti = TOX_N;
    OK(!st_save(OBJ_PATT0, keep, 8 * sizeof keep[0]), "ecrit");
    tox_pat_boot();
    OK(tox_pats[0].used && !tox_pats[2].used && !tox_pats[3].used, "format ou algo inconnu : case libre");

    /* puce de flash inconnue : rien ne s'ecrit, et l'ecran le dit */
    flash_ok = 0;
    w = nor_sum(0, 0x100000);
    tox_pat_save(4);
    tox_pat_said("SAUVE ", 4);
    run(8000);
    OK(nor_sum(0, 0x100000) == w && tox_pat_wait(4) == TW_RAM && tox_ps.pend, "flash inconnue : EN RAM");
    flash_ok = 1;
    run(4000);
    OK(!tox_ps.pend, "flash revenue : ecrit");
    memset(web_nor() + base, 0xFF, 0x4000);
    tox_pat_boot();
    tox_clear();
    S.edited = 0;
}

static uint32_t pix(uint32_t x, uint32_t y) { return web_screen()[y * 240u + x]; }
/* une note plus longue que la page : la barre va au bord de l'ecran, et continue sur les pages suivantes */
static uint32_t barre(uint32_t x, uint32_t c) { uint32_t y, r = 0; for (y = 28; y < 90; y++) r += pix(x, y) == swap16(c); return r; }
static void test_longues(void)
{
    step_t *s = TT->step;
    int32_t len = TT->p[P_SLEN];
    if (song.playing)
        tap(B_PLAY);
    tox_go(PG_STEP);
    tox_clear();
    TT->p[P_SLEN] = 64;
    tox_set_note(12, 60);
    tox_set_long(12, 26);                               /* pas 13 a 38 : trois pages */
    S.cur = 12;
    run(100);
    OK(barre(180, C_V1) == 4 && barre(238, C_V2) == 4, "page 1 : depart %u, bord %u", barre(180, C_V1), barre(238, C_V2));
    shot("21-step-longue-1");
    S.cur = 20;
    run(100);
    OK(barre(2, C_V2) == 4 && barre(120, C_V2) == 4 && barre(238, C_V2) == 4 && !barre(12, C_V1), "page 2 : traversee");
    S.cur = 40;
    run(100);
    OK(barre(2, C_V2) == 4 && barre(88, C_V2) == 4 && !barre(96, C_V2) && !barre(12, C_V1), "page 3 : la fin");
    shot("22-step-longue-3");
    tox_set_note(16, 64);                               /* une autre note au 1er pas de la page 2 : rien ne vient d'avant */
    S.cur = 20;
    run(100);
    OK(barre(12, C_V1) == 4 && !barre(2, C_V2), "page 2 : coupee par une autre note");
    tox_clear();
    TT->p[P_SLEN] = 32;
    tox_set_note(30, 60);                               /* REC peut tenir une note par-dessus la fin de la boucle */
    s[31].time = s[0].time = s[1].time = ST_TIE;
    S.cur = 30;
    run(100);
    OK(barre(238, C_V2) == 4, "fin de boucle : bord");
    S.cur = 0;
    run(100);
    OK(barre(2, C_V2) == 4 && barre(32, C_V2) == 4 && !barre(40, C_V2), "debut de boucle : la suite");
    tox_clear();                                        /* des TIE sans note : rien a dessiner */
    for (k = 0; k < NSTEP; k++)
        s[k].time = ST_TIE;
    run(100);
    OK(!barre(2, C_V2) && !barre(12, C_V2), "TIE seuls : rien");
    tox_clear();
    TT->p[P_SLEN] = (int16_t)len;
    S.edited = 0;
    S.cur = 0;
}

/* REC a l'arret, en POLY : les touches tenues ensemble vont dans le meme pas ; la page STEP montre et deplace tout l'accord */
static void test_accords(void)
{
    const step_t *s = TT->step;
    int32_t vm = tox_get(X_VMODE), y;
    if (song.playing)
        tap(B_PLAY);
    tox_go(PG_STEP);
    tox_set(X_VMODE, 1);
    tox_clear();
    S.cur = 0;
    if (!song.rec)
        tap(B_REC);
    web_keys(1u << 7);                                  /* do, puis mi, puis sol, sans lacher */
    run(60);
    OK(S.cur == 0 && s[0].n == 1, "accord : le marqueur attend (%d)", S.cur);
    web_keys(1u << 7 | 1u << 11);
    run(60);
    web_keys(1u << 7 | 1u << 11 | 1u << 14);
    run(60);
    web_keys(1u << 14);
    run(60);
    OK(S.cur == 0, "accord : une touche encore tenue, le marqueur attend");
    web_keys(1u << 14 | 1u << 19);                      /* la 4e */
    run(60);
    web_keys(1u << 14 | 1u << 19 | 1u << 21);           /* la 5e : refusee */
    run(60);
    web_keys(0);
    run(60);
    OK(S.cur == 1 && s[0].n == 4 && s[0].note[0] == 60 && s[0].note[1] == 64 && s[0].note[2] == 67 && s[0].note[3] == 72,
       "accord de 4 : pas %d, %u notes, %u %u %u %u", S.cur + 1, s[0].n, s[0].note[0], s[0].note[1], s[0].note[2], s[0].note[3]);
    web_keys(1u << 9 | 1u << 12);                       /* deux touches d'un coup */
    run(60);
    web_keys(0);
    run(60);
    OK(S.cur == 2 && s[1].n == 2, "deux touches d'un coup : pas %d, %u notes", S.cur + 1, s[1].n);
    web_keys(1u << 7);
    run(60);
    turn(EN_K1, 4);                                     /* un autre pas choisi pendant la prise : on y reste */
    web_keys(0);
    run(60);
    OK(S.cur == 6 && s[2].n == 1, "pas choisi pendant la prise : %d", S.cur + 1);
    S.cur = 1;
    web_keys(1u << 7);                                  /* une nouvelle prise remplace l'accord */
    run(60);
    web_keys(0);
    run(60);
    OK(s[1].n == 1 && s[1].note[0] == 60 && S.cur == 2, "nouvelle prise : %u notes", s[1].n);
    web_keys(1u << 7);                                  /* REC coupe pendant la prise */
    run(60);
    tap(B_REC);
    OK(!song.rec && !S.chord && S.cur == 3, "REC coupe : accord fini, pas %d", S.cur + 1);
    web_keys(0);
    run(60);
    /* NOTE : la plus grave, et tout l'accord bouge */
    S.cur = 0;
    OK(tox_get(X_SNOTE) == 60, "NOTE montre la plus grave : %d", tox_get(X_SNOTE));
    tox_set(X_SNOTE, 57);
    OK(s[0].n == 4 && s[0].note[0] == 57 && s[0].note[1] == 61 && s[0].note[2] == 64 && s[0].note[3] == 69, "NOTE deplace l'accord");
    tox_set(X_SNOTE, 127);
    OK(s[0].note[0] == 115 && s[0].note[3] == 127, "NOTE s'arrete quand l'aigue est a 127 : %u %u", s[0].note[0], s[0].note[3]);
    tox_set(X_SNOTE, 60);
    tox_set(X_SLONG, 2);                                /* (le pas 2 est pris : reste 1) */
    run(100);
    for (y = 28, k = 0; y < 90; y++)                    /* le pas 1 : quatre barres separees */
        k += pix(14, (uint32_t)y) == swap16(C_V1) && pix(14, (uint32_t)y - 1u) != swap16(C_V1);
    OK(k == 4, "la page STEP dessine %u barres", k);
    shot("20-step-accord");
    tap(B_PLAY);
    run(40);
    for (i = 0, k = 0; i < NVOICE; i++)
        k += TT->v[i].active && TT->v[i].gate;
    OK(k >= 1 && peak > 0, "l'accord joue : %u voix", k);
    tap(B_PLAY);
    tox_set(X_SNOTE, -1);
    OK(!tox_note_at(0), "NOTE sur -- vide le pas");
    /* MONO : une touche, un pas, comme avant */
    tox_set(X_VMODE, 0);
    tox_clear();
    S.cur = 0;
    tap(B_REC);
    web_keys(1u << 7);
    run(60);
    web_keys(1u << 7 | 1u << 11);
    run(60);
    web_keys(0);
    run(60);
    OK(s[0].n == 1 && s[1].n == 1 && S.cur == 2, "MONO : %u et %u notes, pas %d", s[0].n, s[1].n, S.cur + 1);
    tap(B_REC);
    tox_clear();
    S.edited = 0;
    S.cur = 0;
    tox_set(X_VMODE, vm);
}

/* la suite part d'une machine neuve */
static void boot2(void)
{
    trk[TOX_TRK_WORK].p[P_MUTE] = 0;                    /* (plus une session TOXIC : tout revient au depart) */
    tox_adopt();
    tox_nx.snd = 1;
    tox_nx.bpm_on = tox_nx.now = 0;
    tox_go(PG_HOME);
    run(600);
    tap(B_PLAY);
    run(1500);
}

int main(int argc, char **argv)
{
    int algos = argc > 3 && !strcmp(argv[1], "algos");
    setbuf(stdout, 0);
    dir = argc > (algos ? 4 : 2) ? argv[algos ? 4 : 2] : 0;
    if (argc > 1 && !strcmp(argv[1], "liste")) {
        test_liste();
        return 0;
    }
    boot();
    if (algos)
        test_algos((uint32_t)atoi(argv[2]), (uint32_t)atoi(argv[3]));
    else if (argc > 1 && !strcmp(argv[1], "accords"))
        test_accords();
    else if (argc > 1 && !strcmp(argv[1], "flash"))
        test_flash();
    else if (argc > 1 && !strcmp(argv[1], "longues"))
        test_longues();
    else {
        test_longues();
        boot2();
        test_accords();
        boot2();
        test_patterns();
        if (argc < 2 || strcmp(argv[1], "patterns")) {
            boot2();
            test_ui();
            test_flash();
        }
    }
    printf("%s : %d verifications, %d ratees\n", bad ? "RATE" : "OK", checks, bad);
    return bad != 0;
}
