#!/usr/bin/env bash
# mayhem/build.sh — build nano-node's fuzz harnesses (sanitized) and upstream's numbers test suite
# (normal flags). Upstream's CMake builds the libraries; mayhem/targets.cmake is injected through
# CMAKE_PROJECT_nano-node_INCLUDE to add the harness executables, so no upstream file is edited.
# All dependencies are the git submodules in the checkout (CI checks out with submodules: recursive),
# so the build is offline and re-runnable.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS STANDALONE_FUZZ_MAIN

cd "$SRC"
[ -f submodules/boost/CMakeLists.txt ] || { echo "submodules missing: check out with --recursive" >&2; exit 1; }

FUZZ_TARGETS="fuzz_messages fuzz_bignum fuzz_endpoint_parsing fuzz_block fuzz_block_json fuzz_vote fuzz_config fuzz_telemetry_json"

common=(
  -DCMAKE_PROJECT_nano-node_INCLUDE="$SRC/mayhem/targets.cmake"
  -DACTIVE_NETWORK=nano_dev_network
  -DNANO_TEST=OFF -DNANO_GUI=OFF -DNANO_FUZZER_TEST=OFF
  -DNANO_PRECOMPILED_HEADERS=OFF -DNANO_WARN_TO_ERR=OFF
  -DPORTABLE=ON
)

# 1) Sanitized fuzz build: the whole project (nano_lib, secure, messages, node, deps) is compiled with
#    the sanitizers, libFuzzer edge instrumentation and DWARF-3.
FUZZ_CFLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
# LeakSanitizer off at build time: mayhem/lsan_off.cc (__lsan_is_turned_off) is linked into every
# fuzz and -standalone binary by targets_body.cmake.
cmake -S "$SRC" -B mayhem/build-fuzz "${common[@]}" -DMAYHEM_MODE=fuzz \
  -DMAYHEM_LSAN_OFF="$SRC/mayhem/lsan_off.cc" \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS" \
  -DCMAKE_C_FLAGS_DEBUG="-O1" -DCMAKE_CXX_FLAGS_DEBUG="-O1"
targets=()
for t in $FUZZ_TARGETS; do targets+=(--target "$t" --target "$t-standalone"); done
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS" "${targets[@]}"
for t in $FUZZ_TARGETS; do
  cp -f "mayhem/build-fuzz/out/$t" "mayhem/build-fuzz/out/$t-standalone" "$SRC/"
done

# 2) Test build with the project's normal flags: upstream's nano/core_test/numbers.cpp (gtest).
cmake -S "$SRC" -B mayhem/build-test "${common[@]}" -DMAYHEM_MODE=test \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build-test -j"$MAYHEM_JOBS" --target mayhem_numbers_test
