#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FTX="$ROOT/src/digital/ftx"
LIB="$FTX/ft8_lib"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="$(command -v cc)"
CXX="$(command -v c++)"
for source in \
  "$LIB/ft8/constants.c" "$LIB/ft8/crc.c" "$LIB/ft8/decode.c" \
  "$LIB/ft8/encode.c" "$LIB/ft8/ldpc.c" "$LIB/ft8/message.c" \
  "$LIB/ft8/text.c" "$LIB/common/monitor.c" "$LIB/fft/kiss_fft.c" "$LIB/fft/kiss_fftr.c"; do
  object="$BUILD/$(basename "$source" .c).o"
  "$CC" -std=c11 -O2 -w -I"$ROOT/tests/stubs" -I"$LIB" -I"$FTX" -c "$source" -o "$object"
done
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -Wno-error=class-memaccess -Wno-error=stringop-truncation \
  -I"$ROOT/tests/stubs" -I"$FTX" -I"$LIB" \
  "$FTX/FtxDecoder.cpp" "$ROOT/tests/ftx_decoder_vectors.cpp" \
  "$ROOT/tests/stubs/FtxMemoryBridgeStub.cpp" "$BUILD"/*.o -lm -o "$BUILD/ftx_decoder_vectors"

# Build the Experimental/Amberwave engine in an isolated object set so its
# identically named FT8 C symbols never collide with the Original engine.
for source in \
  "$FTX/experimental/ft8/constants.c" "$FTX/experimental/ft8/crc.c" \
  "$FTX/experimental/ft8/decode.c" "$FTX/experimental/ft8/encode.c" \
  "$FTX/experimental/ft8/ldpc.c" "$FTX/experimental/ft8/message.c" \
  "$FTX/experimental/ft8/text.c" "$FTX/experimental/fft/kiss_fft.c" \
  "$FTX/experimental/fft/kiss_fftr.c"; do
  object="$BUILD/experimental_$(basename "$source" .c).o"
  "$CC" -std=c11 -O2 -w -I"$ROOT/tests/stubs" \
    -I"$FTX/experimental" -I"$FTX/experimental/ft8" \
    -I"$FTX/experimental/fft" -c "$source" -o "$object"
done
"$CXX" -std=c++17 -O2 -Wall -Wextra -Werror -Wno-error=class-memaccess -Wno-error=stringop-truncation \
  -I"$ROOT/tests/stubs" -I"$FTX" -I"$FTX/experimental" \
  -I"$FTX/experimental/ft8" -I"$FTX/experimental/fft" \
  "$FTX/experimental/ExperimentalFtxDecoder.cpp" \
  "$FTX/experimental/common/ExperimentalMonitor.cpp" \
  "$ROOT/tests/experimental_ftx_decoder_vectors.cpp" \
  "$ROOT/tests/stubs/FtxMemoryBridgeStub.cpp" \
  "$BUILD"/experimental_*.o -lm -o "$BUILD/experimental_ftx_decoder_vectors"
if [[ "${1:-}" == "--ft8-regressions" ]]; then
  "$BUILD/experimental_ftx_decoder_vectors" --active-ft8-only
  "$BUILD/ftx_decoder_vectors" --ft8-only
else
  # Report both complete legacy suites even if one fails.
  status=0
  "$BUILD/experimental_ftx_decoder_vectors" || status=1
  "$BUILD/ftx_decoder_vectors" || status=1
  exit "$status"
fi
