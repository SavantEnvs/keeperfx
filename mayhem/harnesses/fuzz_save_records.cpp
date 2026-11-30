/* Fuzzes the small record files the game reads from its data folders (src/kfx/save/SaveRecordFiles.cpp,
 * SaveCampaignProgress.cpp): the high score table, the "continue" link file, campaign progress (.cid),
 * and the SFK_Resync thing list. The first byte picks the reader, the rest is the file, served from an
 * in-memory filesystem (tests/save/MemoryFileSystem.h) as tests/save/kfx_record_file_tests.cpp does. */
#include "pre_inc.h"
#include "config_campaigns.h"
#include "game_merge.h"
#include "kfx/save/SaveTypes.h"
#include "post_inc.h"
#include "kfx/save/SaveUnionArms.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "MemoryFileSystem.h"
#include "kfx/save/SaveManager_Internal.h"
#include "kfx/save/core/save_recfile.h"
#include "kfx/save/core/schema/save_tables_decl.h"

extern "C" int LbJustLog(const char *, ...) { return 0; }
extern "C" int LbWarnLog(const char *, ...) { return 0; }
extern "C" int LbErrorLog(const char *, ...) { return 0; }

static IntralevelData *ilvl;

extern "C" int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    save_register_standalone_selectors();
    ilvl = static_cast<IntralevelData *>(calloc(1, sizeof(IntralevelData)));
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if ((size < 1) || (size > SAVE_MAX_RAW_LEN))
        return -1;
    MemoryFileSystem fs;
    fs.files["f"] = std::vector<uint8_t>(data + 1, data + size);
    SaveError err;
    memset(&err, 0, sizeof(err));
    switch (data[0] & 3)
    {
    case 0: {
        std::vector<HighScore> hs;
        (void)savefile::ReadRecords(fs, "f", hs, &err);
        break;
    }
    case 1: {
        ContinueData cd;
        memset(&cd, 0, sizeof(cd));
        (void)savefile::ReadRecord(fs, "f", cd, &err);
        break;
    }
    case 2: {
        std::vector<uint8_t> custom;
        memset(ilvl, 0, sizeof(*ilvl));
        (void)campaignprogress::Read(fs, "f", ilvl, &custom, &err);
        break;
    }
    default: {
        void *records = nullptr;
        uint32_t count = 0;
        (void)save_recfile_parse(data + 1, (uint32_t)(size - 1), SFK_Resync, &save_desc_Thing, sizeof(Thing),
            &records, &count, &err);
        free(records);
        break;
    }
    }
    return 0;
}
