/* Fuzzes a KeeperFX savegame (.sav, KFXS container) the way savegame::Read (src/kfx/save/SaveGameFile.cpp)
 * loads it: container reader + zlib chunk unpack, the file's own schema (SCHM), the META/GAME/ILVL records
 * decoded against it, the migrations, then the NAMS check and the CONF overlay the load applies.
 * The selectors are the standalone ones the tests and tools register (no game config is loaded). */
#include "common.h"

static struct Game *game_state;
static struct IntralevelData *ilvl;
static struct CatalogueEntry *centry;

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    save_register_standalone_selectors();
    game_state = (struct Game *)calloc(1, sizeof(struct Game));
    ilvl = (struct IntralevelData *)calloc(1, sizeof(struct IntralevelData));
    centry = (struct CatalogueEntry *)calloc(1, sizeof(struct CatalogueEntry));
    return 0;
}

struct Raw { uint8_t *data; uint32_t len; uint32_t flags; int present; };

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct SaveError err;
    struct SaveReader reader;
    struct SaveChunk chunk;
    struct Raw meta = {0}, sch = {0}, nams = {0}, conf = {0}, game = {0}, lvl = {0}, cild = {0}, lua = {0};
    enum SaveResult r;
    if (size > SAVE_MAX_RAW_LEN)
        return -1;
    memset(&err, 0, sizeof(err));
    r = save_reader_open(&reader, data, (uint32_t)size, &err);
    while (r == SVR_Ok)
    {
        struct Raw *dst = NULL;
        r = save_reader_next(&reader, &chunk, &err);
        if (r != SVR_Ok)
            break;
        switch (chunk.id)
        {
        case SCID_Meta: dst = &meta; break;
        case SCID_Schema: dst = &sch; break;
        case SCID_Names: dst = &nams; break;
        case SCID_Config: dst = &conf; break;
        case SCID_Game: dst = &game; break;
        case SCID_Level: dst = &lvl; break;
        case SCID_Lua: dst = &lua; break;
        case SCID_CustomIntralevelData: dst = &cild; break;
        default: break;
        }
        if (dst == NULL)
            continue;
        free(dst->data);
        dst->data = NULL;
        r = save_chunk_unpack(&chunk, &dst->data, &dst->len, &err);
        dst->flags = chunk.flags;
        dst->present = (r == SVR_Ok);
    }
    if (r == SVR_NotFound)
        r = SVR_Ok;
    if ((r == SVR_Ok) && meta.present && sch.present && game.present && lvl.present)
    {
        struct SaveFileSchema fs;
        memset(&fs, 0, sizeof(fs));
        r = save_schema_decode(sch.data, sch.len, &fs, &err);
        if (r == SVR_Ok)
        {
            struct SaveDecoder dec;
            uint32_t used;
            save_decoder_init(&dec, &fs, SVM_Save);
            memset(centry, 0, sizeof(*centry));
            memset(game_state, 0, sizeof(*game_state));
            memset(ilvl, 0, sizeof(*ilvl));
            save_decoder_set_chunk_flags(&dec, meta.flags);
            r = save_decode_record(&dec, &save_desc_CatalogueEntry, meta.data, meta.len, &used, centry, &err);
            if (r == SVR_Ok)
            {
                save_decoder_set_chunk_flags(&dec, game.flags);
                r = save_decode_record(&dec, &save_desc_Game, game.data, game.len, &used, game_state, &err);
            }
            if (r == SVR_Ok)
            {
                save_decoder_set_chunk_flags(&dec, lvl.flags);
                r = save_decode_record(&dec, &save_desc_IntralevelData, lvl.data, lvl.len, &used, ilvl, &err);
            }
            if (r == SVR_Ok)
            {
                struct SaveLoadCtx ctx = { game_state, &dec, reader.minor };
                r = save_migrations_run(&ctx, "Game", &err);
                ctx.state = ilvl;
                if (r == SVR_Ok)
                    r = save_migrations_run(&ctx, "IntralevelData", &err);
            }
            save_decoder_free(&dec);
            if ((r == SVR_Ok) && nams.present)
                r = save_names_check(nams.data, nams.len, game_state, &err);
            if ((r == SVR_Ok) && conf.present)
                (void)save_config_overlay_apply(conf.data, conf.len, &game_state->conf, &err);
        }
        save_schema_free(&fs);
    }
    free(meta.data); free(sch.data); free(nams.data); free(conf.data);
    free(game.data); free(lvl.data); free(cild.data); free(lua.data);
    return 0;
}
