/* Fuzzes save_config_overlay_apply (src/kfx/save/core/save_config_overlay.cpp): the CONF chunk body of a
 * save, a list of config field paths + values applied onto struct Configs when the save is loaded. */
#include "common.h"

static struct Configs *cfg;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    save_register_standalone_selectors();
    cfg = (struct Configs *)calloc(1, sizeof(struct Configs));
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct SaveError err;
    if (size > SAVE_MAX_RAW_LEN)
        return -1;
    memset(&err, 0, sizeof(err));
    memset(cfg, 0, sizeof(*cfg));
    (void)save_config_overlay_apply(data, (uint32_t)size, cfg, &err);
    return 0;
}
