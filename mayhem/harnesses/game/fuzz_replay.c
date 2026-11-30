/* Fuzzes the replay (packet file, .fxpkt) reader, src/replay.c, the way -packetload plays a replay back:
 * open_packet_file_for_load(fname) parses the header through SaveManager_ReadReplayHeader
 * (src/kfx/save/SaveReplayHeader.cpp: the PacketSaveHead, the CatalogueEntry, the optional struct Game and the
 * intralevel data, into game/intralvl), builds the packet schema decoder, then count_stored_turns() decodes every
 * turn once (the bit-packed zero-run/literal/raw-block codec, the residual packets, the long-turn records). Each
 * stored turn is then read again with load_packets_for_turn(turn), as the game loop does, which also applies the
 * long-turn records (chat, chat commands, paused actions, spectator notices, resyncs, network stops).
 *
 * The input is written to <runtime dir>/replay.fxpkt. Setup, once (game_setup.h): the shipped configs loaded the
 * way load_stats_files() loads them.
 * State reset per input: once the header is read, the Lua state is opened fresh (open_lua_script, as at level
 * start: the shipped fxdata/lua/init.lua, no map00001.lua) and closed after. struct Game and intralvl (both
 * written by the header decode and the records) and the ReplayState `replay` are restored from a snapshot taken after setup. open_packet_file_for_load resets the
 * codec's file statics (reset_packet_codec, the schema decoder); close_packet_file frees the decoder and the
 * pending resync, and disable_packet_mode (called by load_packets_for_turn on a bad turn) closes the file too. */
#include "pre_inc.h"
#include "config.h"
#include "config_campaigns.h"
#include "config_strings.h"
#include "dungeon_stats.h"
#include "room_library.h"
#include "game_legacy.h"
#include "game_merge.h"
#include "replay.h"
#include "kfx/save/SaveTypes.h"
#include "post_inc.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_setup.h"

extern unsigned char quit_game; /* src/main.cpp (keeperfx.hpp is C++) */
/* src/lua_base.h (not included: it needs the LuaJIT headers) */
TbBool open_lua_script(LevelNumber lvnum);
void close_lua_script(void);

/* A cap on the turns replayed per input, so a long replay does not stall the fuzzer (count_stored_turns has
 * already decoded all of them once). */
#define MAX_TURNS 2048

static char path[OS_ABSPATH_SIZE];
static struct Game *game_snapshot;
static struct IntralevelData intralvl_snapshot;
static struct ReplayState replay_snapshot;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    char dir[PATH_MAX];
    setup_game_runtime((*argv)[0], "kfx-pck", dir);
    snprintf(path, sizeof(path), "%s/replay.fxpkt", dir);
    game_snapshot = malloc(sizeof(struct Game));
    if (game_snapshot == NULL)
        abort();
    memcpy(game_snapshot, &game, sizeof(struct Game));
    memcpy(&intralvl_snapshot, &intralvl, sizeof(intralvl));
    memcpy(&replay_snapshot, &replay, sizeof(replay));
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
    memcpy(&game, game_snapshot, sizeof(struct Game));
    memcpy(&intralvl, &intralvl_snapshot, sizeof(intralvl));
    memcpy(&replay, &replay_snapshot, sizeof(replay));
    replay.load_enable = true;

    struct CatalogueEntry centry;
    if (open_packet_file_for_load(path, &centry))
    {
        /* A level being played always has its Lua state open (open_lua_script, at level start): the chat
         * records call the OnChatMsg trigger in it. Opened fresh per input (the shipped fxdata/lua/init.lua),
         * so no Lua globals carry over. */
        open_lua_script(1);
        for (GameTurn t = 0; (t < replay.turns_stored) && (t < MAX_TURNS) && replay.fopened; t++)
            load_packets_for_turn(t);
        close_packet_file();
        close_lua_script();
    }
    replay.load_enable = false;
    quit_game = 0;
    return 0;
}
