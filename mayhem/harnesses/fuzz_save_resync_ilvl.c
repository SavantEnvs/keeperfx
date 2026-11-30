/* Fuzzes the intralevel multiplayer resync blob a client receives from the host
 * (save_resync_decode_intralevel, src/kfx/save/core/save_resync.cpp). The whole input is the blob.
 * Split out of save-resync so this decoder is not throttled by that target's per-input clear of the
 * ~19.7 MB struct Game; struct IntralevelData is cleared on every input here. */
#include "common.h"

static struct IntralevelData *ilvl;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    save_register_standalone_selectors();
    ilvl = (struct IntralevelData *)calloc(1, sizeof(struct IntralevelData));
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct SaveError err;
    if (size > SAVE_MAX_RAW_LEN)
        return -1;
    memset(&err, 0, sizeof(err));
    memset(ilvl, 0, sizeof(*ilvl));
    (void)save_resync_decode_intralevel(data, (uint32_t)size, ilvl, &err);
    return 0;
}
