#!/usr/bin/env bash
# Independent RX test only; no upstream GPL source/decoding tables downloaded or linked.
set -euo pipefail
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
base="firmware/galaxy-os"
core="$base/src/digital/js8"
curl --fail --location --retry 3 --max-time 60 \
  'https://raw.githubusercontent.com/js8call/js8call/a7ff1be0b389d287fdc56e2ea0d06962aa68127d/media/tests/A_1_4.wav' \
  -o "$tmp/A_1_4.wav"
test "$(git hash-object "$tmp/A_1_4.wav")" = 69363b1f7fc899d07de67b6ccd8b98697f1504a6
curl --fail --location --retry 3 --max-time 60 \
  'https://raw.githubusercontent.com/js8call/js8call/a7ff1be0b389d287fdc56e2ea0d06962aa68127d/media/tests/A_2_1.wav' \
  -o "$tmp/A_2_1.wav"
test "$(git hash-object "$tmp/A_2_1.wav")" = d986a4e5a9cc654dffbfadae73ec35cc9cea1d83
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -DGALAXY_JS8_RX_HOST_TEST=1 \
  "$base/tests/js8_normal_host_test.cpp" \
  "$core/Js8NormalSync.cpp" "$core/Js8NormalAcquire.cpp" "$core/Js8NormalDemod.cpp" \
  "$core/Js8NormalCrc12.cpp" "$core/Js8NormalReceiver.cpp" "$core/Js8SparseLdpc.cpp" "$core/Js8MessageParser.cpp" "$core/Js8NormalBlind.cpp" \
  -o "$tmp/js8-normal-host"
"$tmp/js8-normal-host" "$tmp/A_1_4.wav" "$tmp/A_2_1.wav"
