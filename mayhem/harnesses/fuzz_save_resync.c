/* Fuzzes the multiplayer resync blobs a client receives from the host (src/kfx/save/core/save_resync.cpp):
 * the first byte picks the blob (bit 0: struct Game, else struct IntralevelData), the rest is the blob. */
#include "common.h"

static struct Game *game_state;
static struct IntralevelData *ilvl;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    save_register_standalone_selectors();
    game_state = (struct Game *)calloc(1, sizeof(struct Game));
    ilvl = (struct IntralevelData *)calloc(1, sizeof(struct IntralevelData));
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct SaveError err;
    if ((size < 1) || (size > SAVE_MAX_RAW_LEN))
        return -1;
    memset(&err, 0, sizeof(err));
    if (data[0] & 1)
    {
        memset(game_state, 0, sizeof(*game_state));
        (void)save_resync_decode_game(data + 1, (uint32_t)(size - 1), game_state, &err);
    }
    else
    {
        memset(ilvl, 0, sizeof(*ilvl));
        (void)save_resync_decode_intralevel(data + 1, (uint32_t)(size - 1), ilvl, &err);
    }
    return 0;
}
