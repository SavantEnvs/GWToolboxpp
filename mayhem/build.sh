#!/usr/bin/env bash
# mayhem/build.sh — build GWToolbox++'s OS-independent parsers into libFuzzer harnesses.
#
# Upstream builds a 32-bit Windows DLL with MSVC/clang-cl + vcpkg; none of that runs on Linux. The
# parsers that read untrusted data (Gw.dat texture, ffna model + compressed entries, the INI and JSON settings
# files) are plain C++, so they are compiled here directly, with the fuzz flags, from the checkout.
# glaze (header-only, the version upstream's vcpkg baseline pins) is baked into the image under
# /opt/toolchains/deps by mayhem/Dockerfile, so this script never touches the network.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
: "${GLAZE_INCLUDE:=/opt/toolchains/deps/glaze-7.6.0/include}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
DLL="$SRC/GWToolboxdll"
OUT="$SRC/mayhem/out"           # gitignored (mayhem/.gitignore)
mkdir -p "$OUT/test"

# AtexReader.cpp uses MSVC's __int64; ToolboxIni.cpp's BUILD_DLL drops the host-only Logger.
CXXSTD=(-std=c++23 -I"$DLL" -I"$GLAZE_INCLUDE" -D__int64="long long" -DBUILD_DLL)
LIB_SRCS=(
  Utils/GwDat/AtexReader.cpp
  Utils/GwDat/AtexDecompress.cpp
  Utils/GwDat/AtexAsm.cpp
  Utils/GwDat/xentax.cpp
  Utils/ArenaNetFileParser.cpp
  ToolboxIni.cpp
  Utils/SettingsDoc.cpp
)

# 1) The project's parsers, sanitized + DWARF 3, compiled twice: with SanitizerCoverage for the
#    libFuzzer binaries, and without it for the standalone reproducers (which link no fuzzer runtime).
SANCOV="-fsanitize=fuzzer-no-link"
build_objs() {  # <dir> <extra flags>
  local dir="$1" extra="$2" s o
  mkdir -p "$dir"
  OBJS=()
  for s in "${LIB_SRCS[@]}"; do
    o="$dir/$(basename "${s%.cpp}").o"
    relax=()
    # ToolboxIni's typed getters memcpy 0 bytes from an empty value's null string_view data
    # (FastIniSection::GetDouble etc.) on every "key=" line: benign, and it would halt the INI
    # target on nearly every input. Only this UBSan check, only in this file, is relaxed.
    [ -n "$SANITIZER_FLAGS" ] && [ "$s" = ToolboxIni.cpp ] && relax=(-fno-sanitize=nonnull-attribute)
    # FFNA chunks start at file offset 5, so FindChunk's Chunk* reads are misaligned on every
    # ffna file by design of the format (harmless on x86, the only target upstream ships for).
    # Only the alignment check, only in this file, is relaxed.
    [ -n "$SANITIZER_FLAGS" ] && [ "$s" = Utils/ArenaNetFileParser.cpp ] && relax=(-fno-sanitize=alignment)
    $CXX $SANITIZER_FLAGS "${relax[@]}" $extra $DEBUG_FLAGS -O1 "${CXXSTD[@]}" -c "$DLL/$s" -o "$o"
    OBJS+=("$o")
  done
  for h in "${HARNESSES[@]}"; do
    $CXX $SANITIZER_FLAGS $extra $DEBUG_FLAGS -O1 "${CXXSTD[@]}" -c "$SRC/mayhem/harnesses/fuzz_$h.cpp" -o "$dir/fuzz_$h.o"
  done
}
HARNESSES=(atex xentax toolboxini settingsdoc)
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/standalone_main.o"

# 2) Each harness twice: libFuzzer binary + run-once standalone reproducer.
build_objs "$OUT/fuzz" "$SANCOV"
for h in "${HARNESSES[@]}"; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/fuzz/fuzz_$h.o" "${OBJS[@]}" \
    "$OUT/lsan_off.o" -o "$SRC/fuzz_$h"
done
build_objs "$OUT/standalone" ""
for h in "${HARNESSES[@]}"; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/standalone_main.o" "$OUT/standalone/fuzz_$h.o" "${OBJS[@]}" \
    "$OUT/lsan_off.o" -o "$SRC/fuzz_$h-standalone"
done

# 3) Known-answer self test of the settings parsers, normal flags (run by mayhem/test.sh).
$CXX -O1 $COVERAGE_FLAGS "${CXXSTD[@]}" "$SRC/mayhem/harnesses/selftest.cpp" \
  "$DLL/ToolboxIni.cpp" "$DLL/Utils/SettingsDoc.cpp" -o "$OUT/test/selftest"
