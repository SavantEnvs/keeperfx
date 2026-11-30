/* Fuzzes the rules.cfg loader (src/config_rules.c) through its own entry, keeper_rules_file_data: the game
 * calls .pre_load_func (set_rules_defaults) then .load_func (load_rules_config_file) on rules.cfg from the
 * install dir, a campaign dir and every mod (load_config, src/config.c). The input is written to a
 * scratch rules.cfg (load_rules_config_file reads it with LbFileLengthRnc/LbFileLoadAt, RNC-packed or not)
 * and parsed: the [game] .. [health] named-field blocks (PayDayProgress & co. into game.conf.rules and
 * game.pay_day_progress), [research] and [sacrifices].
 * State reset per input: set_rules_defaults() rewrites every named field; the research and sacrifice lists,
 * which the parser only clears when the input has those blocks, are cleared first. */
#include "pre_inc.h"
#include "config.h"
#include "config_rules.h"
#include "room_library.h"
#include "post_inc.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* src/config_rules.c, not in its header */
void clear_sacrifice_recipes(void);

static char path[4096];

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
    (void)argc; (void)argv;
    const char *tmp = getenv("TMPDIR");
    char dir[4000];
    snprintf(dir, sizeof(dir), "%s/kfx-rules-XXXXXX", (tmp && *tmp) ? tmp : "/tmp");
    if (mkdtemp(dir) == NULL)
        abort();
    snprintf(path, sizeof(path), "%s/rules.cfg", dir);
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
    clear_research_for_all_players();
    clear_sacrifice_recipes();
    keeper_rules_file_data.pre_load_func();
    (void)keeper_rules_file_data.load_func(path, CnfLd_Standard);
    return 0;
}
