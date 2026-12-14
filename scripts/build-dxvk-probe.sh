#!/bin/sh
# Build the small Android ARM64 Vulkan capability probe used to validate
# DXVK requirements on the target phone. No adb/PC-side test harness needed.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
NDK="${ANDROID_NDK_ROOT:?set ANDROID_NDK_ROOT}"
CC="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
OUT="${1:-$ROOT/out}"
mkdir -p "$OUT"
"$CC" -O2 -Wall -Wextra "$ROOT/tests/probes/dxvk_requirements.c" -o "$OUT/dxvk_requirements" -ldl
file "$OUT/dxvk_requirements"
