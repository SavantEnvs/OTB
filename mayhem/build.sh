#!/usr/bin/env bash
#
# mayhem/build.sh — builds OTB (sanitized, static) + the fuzz harnesses, and an unsanitized
# copy of OTB + a known-answer oracle program for mayhem/test.sh.
# Everything is built under /mayhem/build/ (gitignored by upstream's .gitignore "build" rule).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS
cd "$SRC"

HARNESSES="fuzz_s1_safe;fuzz_geom_metadata;fuzz_dimap_xml;fuzz_extended_filename"
BIN="$SRC/build/bin"
mkdir -p "$BIN"

# OTB's configure-time try_run checks (GDAL, ...) execute sanitized binaries: leak reports would fail them.
# (Configure-time only; the fuzz binaries link lsan_off.cc.)
export ASAN_OPTIONS=detect_leaks=0

# Upstream's otbGDALDatasetWrapper.h says itkTypeMacro(GDALImageIO, ...) inside class GDALDatasetWrapper;
# ITK >= 5.4 static_asserts that the macro argument is the class name, so OTB does not compile against
# Debian's ITK 5.4. Upstream files must stay untouched, so the asserts are compiled out (-D on the command line).
NOASSERT='"-Dstatic_assert(...)="'

otb_configure() { # <builddir> <cflags> <cxxflags> <ldflags>
  cmake -S "$SRC" -B "$1" -G Ninja -DBUILD_TESTING=OFF -DBUILD_SHARED_LIBS=OFF -DOTB_WRAP_QGIS=OFF \
    -DOTB_USE_OPENMP=OFF -DCMAKE_BUILD_TYPE=Release \
    "-DCMAKE_C_FLAGS=$2" "-DCMAKE_CXX_FLAGS=$3 -w $NOASSERT" "-DCMAKE_EXE_LINKER_FLAGS=$4"
  cmake --build "$1" -j"$MAYHEM_JOBS" --target OTBMetadata OTBIOGDAL OTBImageIO OTBExtendedFilename OTBVectorDataIO
}

# 1) the project, sanitized, DWARF 3
otb_configure "$SRC/build/otb-san" "$SANITIZER_FLAGS $DEBUG_FLAGS" "$SANITIZER_FLAGS $DEBUG_FLAGS" "$SANITIZER_FLAGS"

# 2) the harnesses: fuzzer + standalone reproducer, both with LSan off
cmake -S "$SRC/mayhem" -B "$SRC/build/fuzz" -G Ninja -DOTB_SRC_DIR="$SRC" -DOTB_BUILD_DIR="$SRC/build/otb-san" \
  "-DHARNESSES=$HARNESSES" -DOUT_DIR="$BIN" -DCMAKE_BUILD_TYPE=Release \
  "-DCMAKE_C_FLAGS=$SANITIZER_FLAGS $DEBUG_FLAGS" "-DCMAKE_CXX_FLAGS=$SANITIZER_FLAGS $DEBUG_FLAGS -w $NOASSERT" \
  "-DCMAKE_EXE_LINKER_FLAGS=$SANITIZER_FLAGS"
cmake --build "$SRC/build/fuzz" -j"$MAYHEM_JOBS"

# 3) the test oracle with the project's NORMAL flags (no sanitizers)
otb_configure "$SRC/build/otb-norm" "$COVERAGE_FLAGS" "$COVERAGE_FLAGS" "$COVERAGE_FLAGS"
cmake -S "$SRC/mayhem" -B "$SRC/build/oracle" -G Ninja -DOTB_SRC_DIR="$SRC" -DOTB_BUILD_DIR="$SRC/build/otb-norm" \
  -DENABLE_ORACLE=ON -DOUT_DIR="$BIN" -DCMAKE_BUILD_TYPE=Release \
  "-DCMAKE_CXX_FLAGS=$COVERAGE_FLAGS -w $NOASSERT" "-DCMAKE_EXE_LINKER_FLAGS=$COVERAGE_FLAGS"
cmake --build "$SRC/build/oracle" -j"$MAYHEM_JOBS"
