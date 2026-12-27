#!/usr/bin/env bash
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"

CORE=(
  "$ROOT/cpp/bmp_decoder.c"
  "$ROOT/cpp/bmp_metadata.c"
  "$ROOT/cpp/bmp_rows.c"
  "$ROOT/cpp/bmp_rle.c"
  "$ROOT/cpp/bmp_crop.c"
  "$ROOT/cpp/bmp_resize.c"
  "$ROOT/cpp/bmp_transform.c"
)

COMMON=(
  -g -O1 -fno-omit-frame-pointer
  -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all
  -I"$ROOT/cpp"
  -I"$ROOT/cpp/fuzz/jni_include"
  -I"$HERE"
)

clang "${COMMON[@]}" \
  "${CORE[@]}" "$ROOT/cpp/bmp_jni.c" \
  "$HERE/mock_jni.c" "$HERE/fuzz_decode_native.c" \
  -o "$HERE/jni_decode_harness"

clang "${COMMON[@]}" \
  "${CORE[@]}" "$ROOT/cpp/bmp_jni.c" \
  "$HERE/mock_jni.c" "$HERE/fuzz_edit_native.c" \
  -o "$HERE/jni_edit_harness"

echo "built:"
echo "  $HERE/jni_decode_harness"
echo "  $HERE/jni_edit_harness"
