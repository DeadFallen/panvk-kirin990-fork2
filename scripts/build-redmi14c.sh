#!/bin/sh
# Build the Redmi 14C-targeted ARM64 PanVK package.
# Usage: ANDROID_NDK_ROOT=... scripts/build-redmi14c.sh [workdir] [version]
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${1:-$ROOT/work}"
VERSION="${2:-0.1.0-redmi14c}"
export PANVK_TARGET_NAME=PanVK-G52-MT6769-Redmi14C
export PANVK_TARGET_GPU="Mali-G52 MC2"
export PANVK_TARGET_PLATFORM="Xiaomi Redmi 14C / MediaTek MT6769"
export PANVK_KBASE_RELEASE=MT6769-kernel-6.6.118-uapi-unknown
export PANVK_PACKAGE_AUTHOR=DeadFallen
sh "$ROOT/scripts/prepare-tree.sh" "$WORK"
sh "$ROOT/scripts/build-android.sh" "$WORK" "$VERSION"
TARGET="PanVK-G52-MT6769-Redmi14C"
sh "$ROOT/scripts/package-winlator-wcp.sh" "$WORK/dist/$TARGET-$VERSION.zip" "$VERSION" "$WORK/dist"
