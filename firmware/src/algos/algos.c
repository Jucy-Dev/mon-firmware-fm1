/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Julien Salies */
/* Le registre des algos de TIMBRE. Inclus par eng_sfx.c. Les ondes ACID, FM, NOISE et BITMASK sont à part : elles lisent le patch du moteur.
 *
 * AJOUT À LA FIN SEULEMENT : l'indice est le numéro rangé dans les presets (sfx_patch_t.alg). L'ordre du potard ALGO est une autre liste
 * (proto/maquette/liste.py aujourd'hui), qu'on peut changer sans casser une sauvegarde, comme ENGINES[] et ENGINE_ORDER[] de Felucca. */
#include "alg.h"
#include "alg_logic.c"
#include "alg_walsh.c"
#include "alg_byte.c"
#include "alg_fbam.c"
#include "alg_feedfm.c"
#include "alg_modfm.c"
#include "alg_dsf.c"
#include "alg_vps.c"
#include "alg_fold.c"
#include "alg_terrain.c"
#include "alg_additive.c"
#include "alg_vosim.c"
#include "alg_croisee.c"
#include "alg_gendyn.c"
#include "alg_rungler.c"
#include "alg_pulsar.c"
#include "alg_banded.c"
#include "alg_karplus.c"
#include "alg_mesh.c"
#include "alg_phisem.c"
#include "alg_subharm.c"
#include "alg_lorenz.c"
#include "alg_lenia.c"
#ifdef ALG_ESSAIS                                      /* 7 timbres à l'écoute (proto/maquette/faire.sh nouveaux) : pas encore dans le firmware */
#include "alg_larsen.c"
#include "alg_syrinx.c"
#include "alg_ressort.c"
#include "alg_hexa.c"
#include "alg_spirale.c"
#include "alg_sync.c"
#include "alg_pokey.c"
#endif

static const alg_t ALGS[] = {
    {"LOGIC", alg_logic, 0, 0, ALG_Z(alg_logic_t)},
    {"WALSH", alg_walsh, 0, 0, ALG_Z(alg_walsh_t)},
    {"BYTE", alg_byte, 0, 0, ALG_Z(alg_byte_t)},
    {"FBAM", alg_fbam, 0, 0, ALG_Z(alg_fbam_t)},
    {"FEEDFM", alg_fbfm, alg_fbfm_on, 0, ALG_Z(alg_fbfm_t)},
    {"MODFM", alg_modfm, 0, 0, ALG_Z(alg_modfm_t)},
    {"DSF", alg_dsf, 0, 0, ALG_Z(alg_dsf_t)},
    {"VPS", alg_vps, 0, 0, ALG_Z(alg_vps_t)},
    {"FOLD", alg_fold, 0, 0, ALG_Z(alg_fold_t)},
    {"TERRAIN", alg_terrain, 0, 0, ALG_Z(alg_terrain_t)},
    {"ADDITIVE", alg_addi, 0, 0, ALG_ZV(alg_addi_t, 6)},
    {"VOSIM", alg_vosim, alg_phase_on, 0, ALG_Z(alg_vosim_t)},
    {"CROISEE", alg_cross, 0, 0, ALG_SV(alg_cross_t, 4)},
    {"GENDYN", alg_gendyn, alg_gendyn_on, 0, ALG_S(alg_gendyn_t)},
    {"RUNGLER", alg_rungler, 0, 0, ALG_Z(alg_rung_t)},
    {"PULSAR", alg_pulsar, alg_phase_on, 0, ALG_S(alg_pulsar_t)},
    {"BANDED", alg_band, 0, 0, ALG_S(alg_band_t)},
    {"KARPLUS", alg_ks, 0, 0, ALG_S(alg_ks_t)},
    {"MESH", alg_mesh, 0, 0, ALG_ZV(alg_mesh_t, 1)},
    {"PHISEM", alg_phisem, alg_phisem_on, 0, ALG_S(alg_phisem_t)},
    {"SUBHARM", alg_sub, 0, 0, ALG_S(alg_sub_t)},
    {"LORENZ", alg_lpad, 0, alg_lz_tick, ALG_S(alg_lpad_t)},
    {"LENIA", alg_lenia, 0, alg_len_tick, ALG_Z(alg_lenia_t)},
#ifdef ALG_ESSAIS
    {"LARSEN", alg_larsen, 0, 0, ALG_S(alg_larsen_t)},
    {"SYRINX", alg_syrinx, alg_syrinx_on, 0, ALG_S(alg_syrinx_t)},
    {"RESSORT", alg_ressort, 0, 0, ALG_ZV(alg_ressort_t, 5)},
    {"HEXA", alg_hexa, 0, 0, ALG_Z(alg_hexa_t)},
    {"SPIRALE", alg_spirale, 0, 0, ALG_Z(alg_spirale_t)},
    {"SYNC", alg_sync, 0, 0, ALG_Z(alg_sync_t)},
    {"POKEY", alg_pokey, 0, 0, ALG_S(alg_pokey_t)},
#endif
};
