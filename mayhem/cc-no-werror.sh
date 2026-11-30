#!/bin/sh
# CMake compiler launcher for the game build: upstream's Helpers.cmake hard-codes -Werror (written for its
# gcc/MinGW CI); clang 19 warns -Wmissing-field-initializers on the config tables. Keep the warnings, drop -Werror.
# For the vendored TOML parser only (deps/centitoml/*.c), UBSan's nonnull-attribute check is off: its expand()
# does memcpy(new, NULL, 0) when a TOML array/table first grows, which fires while loading the game's own
# shipped fxdata/*.toml (load_stats_files), before any fuzz input is read.
# For src/config_creature.c only, UBSan's shift checks are off: parse_creaturetype_job_blocks computes
# creaturejob_desc[i].num = 1 << (i-1) for i = 0 .. INSTANCE_TYPES_MAX-1 (line ~1487: a
# negative exponent at i = 0, 1 << 31 into an int at i = 32) every time creature.cfg is loaded, i.e. on every
# game start, again before any input. ASan and every other check stay on, for these files too.
case "$*" in
    *deps/centitoml/*.c*) exec "$@" -Wno-error -fno-sanitize=nonnull-attribute ;;
    *src/config_creature.c*) exec "$@" -Wno-error -fno-sanitize=shift ;;
esac
exec "$@" -Wno-error
