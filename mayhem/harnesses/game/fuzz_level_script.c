/* Fuzzes the level script loader (src/lvl_script.c) through the two entries the game calls on every level
 * start: preload_script(lvnum) (init_level, src/main_game.c: LEVEL_VERSION and the NEW_*_TYPE /
 * COPY_CREATURE_TYPE commands) and load_script(lvnum) (post_init_level: every other command, its parameters
 * parsed by script_recognize_params and checked/recorded by the command's check function into game.script,
 * the dungeons and game.conf). Both read <levels dir>/mapNNNNN.txt through load_single_map_file_to_buffer
 * (LbFileLengthRnc/LbFileLoadAt, so RNC-packed scripts work too); the input is written there.
 *
 * Setup, once (game_setup.h): a scratch runtime dir whose fxdata/ and creatrs/ link to the repo's shipped
 * config/ dirs, campaign.levels_location = "levels" (FGrp_CmpgLvls), and the shipped configs loaded the way
 * load_stats_files() (src/dungeon_stats.c) loads them (minus spritecolors.toml, see game_setup.h), so the script
 * parser has the real creature, room, trap and spell names to resolve. The script commands do not read sprite
 * colours.
 * State reset per input: the whole struct Game (game.conf, game.script, the dungeons and players, which the
 * script commands write) is restored from a snapshot taken after setup; luascript_loaded is cleared.
 * preload_script/load_script reset the parser's own statics (condition stack, level_file_version,
 * next_command_reusable, text_line_number). */
#include "pre_inc.h"
#include "config.h"
#include "config_campaigns.h"
#include "config_strings.h"
#include "dungeon_stats.h"
#include "room_library.h"
#include "game_legacy.h"
#include "lvl_script.h"
#include "post_inc.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_setup.h"

extern TbBool luascript_loaded; /* src/main_game.c, not in a header */

#define LEVEL_NUM 1

static char path[4096];
static struct Game *snapshot;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    char dir[PATH_MAX];
    setup_game_runtime((*argv)[0], "kfx-lvl", dir);
    snprintf(path, sizeof(path), "%s/levels/map%05u.txt", dir, (unsigned)LEVEL_NUM);
    snapshot = malloc(sizeof(struct Game));
    if (snapshot == NULL)
        abort();
    memcpy(snapshot, &game, sizeof(struct Game));
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL)
        abort();
    if ((size > 0) && (fwrite(data, 1, size, f) != size))
        abort();
    fclose(f);
    memcpy(&game, snapshot, sizeof(struct Game));
    luascript_loaded = false;
    (void)preload_script(LEVEL_NUM);
    (void)load_script(LEVEL_NUM);
    return 0;
}
