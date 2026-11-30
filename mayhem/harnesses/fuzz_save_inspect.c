/* Fuzzes save_inspect_game (src/kfx/save/core/save_inspect.cpp), the header check the load menus run on
 * every file in the save folder (savegame::Inspect reads through a read_at callback, as here). */
#include "common.h"

struct MemSrc { const uint8_t *data; uint32_t len; };

static int mem_read_at(void *ctx, uint32_t off, void *dst, uint32_t len)
{
    const struct MemSrc *m = (const struct MemSrc *)ctx;
    if ((off > m->len) || (len > m->len - off))
        return -1;
    memcpy(dst, m->data + off, len);
    return 0;
}

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    save_register_standalone_selectors();
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct SaveError err;
    struct CatalogueEntry centry;
    struct MemSrc m;
    int ok = 0;
    if (size > SAVE_MAX_RAW_LEN)
        return -1;
    m.data = data;
    m.len = (uint32_t)size;
    memset(&err, 0, sizeof(err));
    memset(&centry, 0, sizeof(centry));
    (void)save_inspect_game(mem_read_at, &m, (uint32_t)size, &save_desc_CatalogueEntry, &centry, &ok, &err);
    return 0;
}
