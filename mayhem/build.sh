#!/usr/bin/env bash
#
# mayhem/build.sh — KeeperFX save-codec fuzz harnesses + upstream's save tests.
#
# The fuzzed code is the self-contained save codec (src/kfx/save/core/*.cpp, the schema tables in
# src/kfx/save/core/schema/*.c) plus the record-file readers (src/kfx/save/SaveRecordFiles.cpp,
# SaveCampaignProgress.cpp), built exactly as upstream's tests/save/build.sh builds them, but with
# $SANITIZER_FLAGS + $DEBUG_FLAGS + SanitizerCoverage. They include the game's struct headers, which
# include SDL3 headers (compile time only); those come from the image at /opt/toolchains/deps (no network).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${SDL_INCLUDES:=-I/opt/toolchains/deps/sdl3-headers-3.4.18/include}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS SDL_INCLUDES

cd "$SRC"
out="$SRC/mayhem/out"
obj="$out/obj"
mkdir -p "$obj/core" "$obj/rec" "$obj/audio" "$obj/h" "$obj/rnc"

defs="-DBFDEBUG_LEVEL=0 -DDEBUG=0"
includes="-Itools/save-layout/stub -Itools/save-tool -Isrc -Itests/save -Ideps/centitoml $SDL_INCLUDES"
# -fsanitize=fuzzer-no-link: coverage on the project code too, not only the harness.
fuzzflags="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"

# 1) The project (save codec + tables + record readers), sanitized and coverage-instrumented.
jobs=()
for f in src/kfx/save/core/*.cpp; do
    jobs+=("$CXX -std=c++17 -w $includes $defs $fuzzflags -c $f -o $obj/core/$(basename "$f").o")
done
for f in src/kfx/save/SaveRecordFiles.cpp src/kfx/save/SaveCampaignProgress.cpp; do
    jobs+=("$CXX -std=c++17 -w $includes $defs $fuzzflags -c $f -o $obj/rec/$(basename "$f").o")
done
for f in src/kfx/save/core/schema/*.c; do
    jobs+=("$CC -std=gnu11 -w $includes $defs $fuzzflags -c $f -o $obj/core/schema_$(basename "$f").o")
done
# The audio decoder front end + the bundled decoders it includes (deps/dr_*.h, deps/stb_vorbis.c), C++20 as upstream.
for f in src/kfx/audio/AudioDecoder.cpp src/kfx/audio/AudioFormats.cpp; do
    jobs+=("$CXX -std=c++20 -w -Isrc $fuzzflags -c $f -o $obj/audio/$(basename "$f").o")
done
jobs+=("$CC -w $fuzzflags -c src/kfx/audio/VorbisDecoder.c -o $obj/audio/VorbisDecoder.c.o")
# The RNC unpacker + the file I/O it loads through (bflib_dernc.c, bflib_fileio.c); ver_defs.h from upstream's stub.
rncinc="-Itools/save-layout/stub -Isrc"
for f in src/bflib_dernc.c src/bflib_fileio.c mayhem/harnesses/rnc/fuzz_rnc_unpack.c; do
    jobs+=("$CC -std=gnu11 -w $rncinc $defs $fuzzflags -c $f -o $obj/rnc/$(basename "$f").o")
done
jobs+=("$CC -std=gnu11 -w $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/harnesses/rnc/rnc_stubs.c -o $obj/rnc/rnc_stubs.o")
# 2) The harnesses + the LSan-off hook + the standalone driver.
for f in mayhem/harnesses/*.c; do
    jobs+=("$CC -std=gnu11 -w $includes $defs $fuzzflags -c $f -o $obj/h/$(basename "$f").o")
done
for f in mayhem/harnesses/*.cpp; do
    jobs+=("$CXX -std=c++20 -w $includes $defs $fuzzflags -c $f -o $obj/h/$(basename "$f").o")
done
jobs+=("$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o $obj/lsan_off.o")
jobs+=("$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c $STANDALONE_FUZZ_MAIN -o $obj/standalone_main.o")
printf '%s\n' "${jobs[@]}" | xargs -P "$MAYHEM_JOBS" -I{} sh -c '{}'

lib=("$obj"/core/*.o)
for h in mayhem/harnesses/fuzz_*.c mayhem/harnesses/fuzz_*.cpp; do
    name="$(basename "${h%.*}")"
    ho="$obj/h/$(basename "$h").o"
    extra=()
    # the record-file readers only go into the record harness, the audio decoders into the audio one
    case "$name" in
        fuzz_save_records) extra=("$obj"/rec/*.o) ;;
        fuzz_audio_decode) extra=("$obj"/audio/*.o) ;;
    esac
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$ho" "${extra[@]}" "${lib[@]}" "$obj/lsan_off.o" -lz -o "$out/$name"
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$obj/standalone_main.o" "$ho" "${extra[@]}" "${lib[@]}" "$obj/lsan_off.o" -lz -o "$out/$name-standalone"
done

rnc=("$obj/rnc/fuzz_rnc_unpack.c.o" "$obj/rnc/bflib_dernc.c.o" "$obj/rnc/bflib_fileio.c.o" "$obj/rnc/rnc_stubs.o" "$obj/lsan_off.o")
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "${rnc[@]}" -o "$out/fuzz_rnc_unpack"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$obj/standalone_main.o" "${rnc[@]}" -o "$out/fuzz_rnc_unpack-standalone"

# 4) The game: upstream's Linux CMake build (all of src/), sanitized + coverage-instrumented, offline: SDL3 and
# SDL3_image are prebuilt in /opt/toolchains/deps (pkg-config), the four kfx-deps lin64 tarballs are put
# where kfx_fetch looks before downloading. The UBSan `alignment` check is off for the game only: struct Game,
# struct Dungeon & co. are #pragma pack(1) by design (save/network layout), so every field access through
# them is "misaligned" and the check fired on every input. ASan and every other UBSan check stay halting.
: "${KFX_DEPS:=/opt/toolchains/deps/kfx-deps-lin64}"
: "${SDL3_PREFIX:=/opt/toolchains/deps/sdl3-3.4.18}"
gb="$out/game"
mkdir -p "$gb/deps" "$obj/game"
for d in astronomy centijson enet6 libcurl; do
    [ -e "$gb/deps/$d.tar.gz" ] || cp "$KFX_DEPS/$d.tar.gz" "$gb/deps/$d.tar.gz"
done
gflags="$SANITIZER_FLAGS -fno-sanitize=alignment $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"
PKG_CONFIG_PATH="$SDL3_PREFIX/lib/pkgconfig" cmake -S . -B "$gb" -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_C_COMPILER_LAUNCHER="$SRC/mayhem/cc-no-werror.sh" -DCMAKE_CXX_COMPILER_LAUNCHER="$SRC/mayhem/cc-no-werror.sh" \
    -DCMAKE_C_FLAGS="$gflags" -DCMAKE_CXX_FLAGS="$gflags" -DCMAKE_C_FLAGS_DEBUG="" -DCMAKE_CXX_FLAGS_DEBUG="" \
    -DCMAKE_EXE_LINKER_FLAGS="$SANITIZER_FLAGS -Wl,-rpath,$SDL3_PREFIX/lib" -DFETCHCONTENT_FULLY_DISCONNECTED=ON
ninja -C "$gb" -j "$MAYHEM_JOBS" keeperfx
# The harness links every object of the keeperfx executable, with the process entry point (main() in
# PlatformLinux.cpp, which only calls kfxmain) renamed so libFuzzer's / the standalone driver's main is used.
objcopy --redefine-sym main=kfx_platform_main "$gb/CMakeFiles/keeperfx.dir/src/kfx/platform/PlatformLinux.cpp.o" "$obj/game/PlatformLinux.nomain.o"
glink="$(ninja -C "$gb" -t commands keeperfx | tail -1 | sed -e 's/^: && //' -e 's/ && :$//' -e 's/-Xlinker --dependency-file=[^ ]*//' \
    -e "s#CMakeFiles/keeperfx.dir/src/kfx/platform/PlatformLinux.cpp.o#$obj/game/PlatformLinux.nomain.o#")"
case "$glink" in *" -o keeperfx "*) ;; *) echo "unexpected keeperfx link line: $glink" >&2; exit 1 ;; esac
for h in mayhem/harnesses/game/fuzz_*.c; do
    name="$(basename "${h%.c}")"
    $CC -std=gnu11 -w $gflags $defs -Isrc -I"$SDL3_PREFIX/include" -Ideps/centitoml -c "$h" -o "$obj/game/$name.o"
    (cd "$gb" && eval "${glink/ -o keeperfx / -o $out/$name $obj/game/$name.o $obj/lsan_off.o $LIB_FUZZING_ENGINE }")
    (cd "$gb" && eval "${glink/ -o keeperfx / -o $out/$name-standalone $obj/game/$name.o $obj/lsan_off.o $obj/standalone_main.o }")
done

# 3) Upstream's own save tests with their normal flags (tests/save/build.sh), for mayhem/test.sh.
env -u CFLAGS_EXTRA CC="$CC" CXX="$CXX" CFLAGS_EXTRA="$COVERAGE_FLAGS" LDFLAGS_EXTRA="$COVERAGE_FLAGS" \
    bash tests/save/build.sh "$out/kfx_save_tests"
# The RNC loader with normal flags, for mayhem/test.sh's known-answer check (mayhem/rnc-unpack/kat).
$CC -std=gnu11 -w $rncinc $defs $COVERAGE_FLAGS -O1 mayhem/harnesses/rnc/rnc_load.c src/bflib_dernc.c src/bflib_fileio.c \
    mayhem/harnesses/rnc/rnc_stubs.c -o "$out/rnc_load"
echo "built: $(ls "$out")"
