/* Shared includes for the KeeperFX save-codec harnesses (mayhem/). Same headers as tests/save/kfx_save_tests.c. */
#include "pre_inc.h"
#include "game_legacy.h"
#include "game_merge.h"
#include "kfx/save/SaveTypes.h"
#include "post_inc.h"
#include "kfx/save/SaveUnionArms.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "kfx/save/core/save_codec.h"
#include "kfx/save/core/save_config_overlay.h"
#include "kfx/save/core/save_inspect.h"
#include "kfx/save/core/save_migrate.h"
#include "kfx/save/core/save_names.h"
#include "kfx/save/core/save_recfile.h"
#include "kfx/save/core/save_resync.h"
#include "kfx/save/core/save_schema.h"
#include "kfx/save/core/save_tables.h"
#include "kfx/save/core/schema/save_tables_decl.h"
