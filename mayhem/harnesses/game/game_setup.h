/* Shared setup for the game-linked harnesses (fuzz_level_script.c, fuzz_replay.c): a scratch runtime dir whose
 * fxdata/ and creatrs/ link to the repo's shipped config/ dirs plus an empty levels/ dir, and the shipped configs
 * loaded the way load_stats_files() (src/dungeon_stats.c) loads them. One config is left out: spritecolors.toml,
 * whose loader (load_spritecolors_config_file, src/config_spritecolors.c:113) writes call_to_arms_graphics[] for
 * every player colour, past the end of the 10-entry array (src/thing_objects.c:113), a global-buffer-overflow on
 * the stock file at every game start. Include after the game headers. */
#ifndef KFX_FUZZ_GAME_SETUP_H
#define KFX_FUZZ_GAME_SETUP_H
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* The config tables load_stats_files() loads (each declared in its config_*.h). */
extern const struct ConfigFileData keeper_translation_file_data, keeper_creaturetp_file_data,
    keeper_terrain_file_data, keeper_objects_file_data, keeper_trapdoor_file_data, keeper_effects_file_data,
    keeper_lenses_file_data, keeper_magic_file_data, creature_states_file_data, keeper_playerstates_file_data,
    keeper_tileset_file_data, keeper_rules_file_data, keeper_textureanim_file_data, keeper_powerhands_file_data,
    keeper_cubes_file_data, keeper_keepcomp_file_data, keeper_slabset_file_data, keeper_columns_file_data;
void init_all_creature_model_stats(void);
void init_creature_model_graphics(void);
TbBool load_sounds_config(void);
TbBool load_default_creaturemodel_config(ThingModel crmodel, unsigned short flags);
TbBool clear_campaign(struct GameCampaign *campgn);
extern char *gui_strings[];

/* load_stats_files() (src/dungeon_stats.c), in its order, minus keeper_spritecolors_file_data (see above). */
static void load_shipped_configs(void)
{
    clear_research_for_all_players();
    init_all_creature_model_stats();
    init_creature_model_graphics();
    load_config(&keeper_translation_file_data, CnfLd_Standard);
    load_config(&keeper_creaturetp_file_data,   CnfLd_ListOnly);
    load_config(&keeper_terrain_file_data,      CnfLd_ListOnly);
    load_config(&keeper_objects_file_data,      CnfLd_ListOnly);
    load_config(&keeper_trapdoor_file_data,     CnfLd_ListOnly);
    load_config(&keeper_effects_file_data,      CnfLd_ListOnly);
    load_config(&keeper_lenses_file_data,       CnfLd_ListOnly);
    load_config(&keeper_magic_file_data,        CnfLd_ListOnly);
    load_config(&creature_states_file_data,     CnfLd_ListOnly);
    load_config(&keeper_playerstates_file_data, CnfLd_ListOnly);
    load_sounds_config();
    load_config(&keeper_terrain_file_data,      CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_objects_file_data,      CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_trapdoor_file_data,     CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_effects_file_data,      CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_tileset_file_data,      CnfLd_Standard);
    load_config(&keeper_lenses_file_data,       CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_magic_file_data,        CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_creaturetp_file_data,   CnfLd_Standard|CnfLd_PreListed);
    load_config(&creature_states_file_data,     CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_rules_file_data,        CnfLd_Standard);
    load_config(&keeper_textureanim_file_data,  CnfLd_Standard);
    load_config(&keeper_powerhands_file_data,   CnfLd_Standard);
    load_config(&keeper_cubes_file_data,        CnfLd_Standard);
    load_config(&keeper_playerstates_file_data, CnfLd_Standard|CnfLd_PreListed);
    load_config(&keeper_keepcomp_file_data,     CnfLd_Standard);
    load_config(&keeper_slabset_file_data,      CnfLd_Standard);
    load_config(&keeper_columns_file_data,      CnfLd_Standard);
    for (int i = 1; i < game.conf.crtr_conf.model_count; i++)
        (void)load_default_creaturemodel_config(i, 0);
}

/* Makes <TMPDIR>/<prefix>-XXXXXX (fxdata -> <repo>/config/fxdata, creatrs -> <repo>/config/creatrs, levels/),
 * found from this binary (<repo>/mayhem/out/<harness>), makes it keeper_runtime_directory, clears the campaign and
 * GUI string tables (no campaign or language file is loaded, so message lookups give "") and loads the shipped
 * configs. Returns the runtime dir in dir[PATH_MAX]. */
static void setup_game_runtime(const char *argv0, const char *prefix, char *dir)
{
    char exe[PATH_MAX], cfg[PATH_MAX + 64], link[PATH_MAX + 64], target[PATH_MAX + 80];
    if (realpath(argv0, exe) == NULL)
        abort();
    snprintf(cfg, sizeof(cfg), "%s/../../config", dirname(exe));
    const char *tmp = getenv("TMPDIR");
    snprintf(dir, sizeof(keeper_runtime_directory), "%s/%s-XXXXXX", (tmp && *tmp) ? tmp : "/tmp", prefix);
    if (mkdtemp(dir) == NULL)
        abort();
    snprintf(link, sizeof(link), "%s/fxdata", dir);
    snprintf(target, sizeof(target), "%s/fxdata", cfg);
    if (symlink(target, link) != 0)
        abort();
    snprintf(link, sizeof(link), "%s/creatrs", dir);
    snprintf(target, sizeof(target), "%s/creatrs", cfg);
    if (symlink(target, link) != 0)
        abort();
    snprintf(link, sizeof(link), "%s/levels", dir);
    if (mkdir(link, 0700) != 0)
        abort();
    snprintf(keeper_runtime_directory, sizeof(keeper_runtime_directory), "%s", dir);
    clear_campaign(&campaign);
    reset_strings(gui_strings, GUI_STRINGS_COUNT - 1);
    snprintf(campaign.levels_location, sizeof(campaign.levels_location), "levels");
    load_shipped_configs();
}
#endif
