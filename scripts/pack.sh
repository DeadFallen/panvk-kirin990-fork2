#!/bin/sh
# pack.sh <libvulkan_panfrost.so> <version> [outdir] [armsx2] — AdrenoTools-compatible ZIP.
set -eu
SO="$1"; VER="$2"; OUT="${3:-.}"; LAYOUT="${4:-}"
LIB=libvulkan_panfrost.so; SUFFIX=""
if [ "$LAYOUT" = armsx2 ]; then LIB=libvulkan_freedreno.so; SUFFIX=-armsx2; fi
TARGET="${PANVK_TARGET_NAME:-PanVK-G76-Kirin990}"
GPU="${PANVK_TARGET_GPU:-Mali-G76 MC16}"
PLATFORM="${PANVK_TARGET_PLATFORM:-Huawei P40 / Kirin 990}"
KBASE="${PANVK_KBASE_RELEASE:-G76-k990}"
AUTHOR="${PANVK_PACKAGE_AUTHOR:-soulexit}"
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT HUP INT TERM
cp "$SO" "$T/$LIB"
GL="$(dirname "$SO")/libGL_memfd.so"
if [ "$LAYOUT" != armsx2 ] && [ -f "$GL" ]; then cp "$GL" "$T/"; fi
MESA_VER="$(strings "$SO" | sed -n 's/.*(Mesa \([0-9][0-9.]*-[a-z]*\) (git-.*/\1/p' | head -1)"
cat > "$T/meta.json" <<JSON
{
  "schemaVersion": 1,
  "name": "$TARGET-$VER",
  "description": "Mesa PanVK over the stock mali_kbase/JM kernel driver for $GPU ($PLATFORM). Experimental device-targeted build; compatibility must be validated on hardware.",
  "author": "$AUTHOR",
  "packageVersion": "$VER",
  "vendor": "Mesa",
  "driverVersion": "Mesa ${MESA_VER:-unknown} / PanVK-kbase $KBASE $VER",
  "minApi": 29,
  "libraryName": "$LIB"
}
JSON
mkdir -p "$OUT"
ZIP="$(cd "$OUT" && pwd)/$TARGET-$VER$SUFFIX.zip"
rm -f "$ZIP"
(cd "$T" && zip -q -r "$ZIP" .)
sha256sum "$ZIP"
