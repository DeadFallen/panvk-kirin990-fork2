#!/bin/sh
# Android ARM64 PanVK build. Target identity is configurable; defaults preserve upstream.
set -eu
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="${1:-$ROOT/work}"
VERSION="${2:-1.0.0-winlator}"
NDK="${ANDROID_NDK_ROOT:?set ANDROID_NDK_ROOT}"
NDK_BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
HT="$WORK/build/host-tools"
KBASE_RELEASE="${PANVK_KBASE_RELEASE:-G76-k990}"
if [ ! -x "$HT/bin/mesa_clc" ]; then
  echo "Bootstrapping Mesa host code generators"
  sh "$ROOT/scripts/bootstrap-host-tools.sh" --mesa "$WORK/mesa" --out "$HT"
else
  echo "Reusing Mesa host code generators"
fi
DEPS="$WORK/zenithblue/work/android-deps"
if [ ! -f "$DEPS/lib/pkgconfig/libdrm.pc" ]; then
  echo "Building Android libdrm dependency (Meson/Ninja output is logged by the pinned build script)"
  ANDROID_NDK_ROOT="$NDK" sh "$WORK/zenithblue/scripts/build-android-deps.sh" --api 29 --out "$DEPS"
else
  echo "Reusing Android dependencies"
fi
B="$WORK/build/android"
mkdir -p "$WORK/build"
cat > "$WORK/build/android.cross.ini" <<INI
[binaries]
c = 'aarch64-linux-android29-clang'
cpp = 'aarch64-linux-android29-clang++'
ar = 'llvm-ar'
strip = 'llvm-strip'
pkg-config = 'pkg-config'

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'

[properties]
pkg_config_libdir = ['$DEPS/lib/pkgconfig']

[built-in options]
c_args = ['-DPANVK_KBASE_RELEASE="$KBASE_RELEASE $VERSION"']
cpp_args = ['-DPANVK_KBASE_RELEASE="$KBASE_RELEASE $VERSION"']
INI
export PATH="$HT/bin:$NDK_BIN:$PATH"
echo "Configuring clean Android PanVK build directory"
rm -rf "$B"
# Android WSI only: Winlator's Vulkan wrapper owns the presentation path.
meson setup "$B" "$WORK/mesa" --cross-file "$WORK/build/android.cross.ini" \
  -Dbuildtype=release -Db_ndebug=true -Dplatforms=android -Dandroid-stub=true \
  -Dandroid-strict=false -Dgallium-drivers= -Dvulkan-drivers=panfrost \
  -Dpanfrost-kmds=kbase -Dmesa-clc=system -Dprecomp-compiler=system \
  -Dxlib-lease=disabled -Degl=disabled -Dgles1=disabled -Dgles2=disabled \
  -Dopengl=false -Dglx=disabled -Dgbm=disabled -Dlibunwind=disabled \
  -Dzstd=disabled -Dpanfrost-rust=false -Dcpp_link_args=-static-libstdc++
echo "Compiling Android PanVK with Ninja"
ninja -j"${PANVK_JOBS:-$(nproc)}" -C "$B"
mkdir -p "$WORK/dist"
"$NDK_BIN/llvm-strip" -o "$WORK/dist/libvulkan_panfrost.so" "$B/src/panfrost/vulkan/libvulkan_panfrost.so"
sh "$ROOT/scripts/pack.sh" "$WORK/dist/libvulkan_panfrost.so" "$VERSION" "$WORK/dist"
