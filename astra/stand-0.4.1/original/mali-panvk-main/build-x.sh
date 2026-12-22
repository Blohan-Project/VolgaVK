#!/bin/bash
# Build the driver for Bannerlator's Wayland mode and package it into dist/.
#
# One libvulkan_panfrost.so with the Android platform and the Wayland window-system integration:
# the AdrenoTools list loads it for X11 games and the Wayland compositor, and the Khronos loader in
# the Wine container loads the same file as the Wayland game driver. It links libwayland-client,
# which the package bundles (with libffi and libandroid-support) from the Termux repository.
#
# usage: ./build-wayland.sh [path-to-android-ndk]
#   The NDK can also come from ANDROID_NDK_HOME or ANDROID_NDK_ROOT.
#   BUILD_DIR overrides the build directory (default: build-x).
#   GRALLOC=0 builds without the gralloc backend, as in build.sh.
# Requires a Linux x86-64 host (Termux's wayland-scanner is an x86-64 Linux program): what
# build.sh requires, plus patchelf, curl, ar, tar, and network access (Termux packages and Meson
# wraps).
set -eu -o pipefail

cd "$(dirname "$0")"

die() { echo "error: $*" >&2; exit 1; }

[ "$(uname -s)" = Linux ] && [ "$(uname -m)" = x86_64 ] || die "needs a Linux x86-64 host"

NDK="${1:-${ANDROID_NDK_HOME:-${ANDROID_NDK_ROOT:-}}}"
[ -n "$NDK" ] && [ -d "$NDK" ] || die "pass the Android NDK path or set ANDROID_NDK_HOME"
BIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
[ -x "$BIN/aarch64-linux-android31-clang" ] || die "no API 31 arm64 compiler in $BIN"
for tool in llvm-strip llvm-readelf llvm-ar; do
   [ -x "$BIN/$tool" ] || die "$tool not found in $BIN"
done
for tool in meson ninja python3 glslangValidator patchelf curl ar tar pkg-config; do
   command -v "$tool" >/dev/null 2>&1 || die "$tool not found in PATH"
done

# --- stage 1: host tools, as in build.sh ----------------------------------------------------------
HOSTB=build-host
if [ ! -f "$HOSTB/build.ninja" ]; then
   meson setup "$HOSTB" \
      -Dbuildtype=release \
      -Dmesa-clc=enabled -Dprecomp-compiler=enabled \
      -Dvulkan-drivers=panfrost -Dgallium-drivers= -Dplatforms= -Dllvm=enabled \
      -Dgles1=disabled -Dgles2=disabled -Degl=disabled -Dglx=disabled -Dgbm=disabled \
      -Dtools= -Dvideo-codecs= \
      -Dallow-fallback-for=libdrm --force-fallback-for=libdrm,expat,zlib \
      -Dlibdrm:default_library=static
fi
ninja -j8 -C "$HOSTB" src/compiler/clc/mesa_clc src/compiler/spirv/vtn_bindgen2 \
   src/panfrost/clc/panfrost_compile
mkdir -p "$HOSTB/bin"
cp "$HOSTB/src/compiler/clc/mesa_clc" "$HOSTB/src/compiler/spirv/vtn_bindgen2" \
   "$HOSTB/src/panfrost/clc/panfrost_compile" "$HOSTB/bin/"
PATH="$PWD/$HOSTB/bin:$PATH"

# --- stage 2: the Termux packages -----------------------------------------------------------------
BUILD="${BUILD_DIR:-build-x}"
mkdir -p "$BUILD"
BUILD="$(cd "$BUILD" && pwd)"

# libwayland-client and its dependencies for the phone, and a wayland-scanner of the same version
# for this machine.
TERMUX_REPO="https://packages-cf.termux.dev/apt/termux-main"
TERMUX_PKGS="libwayland libwayland-protocols libffi libandroid-support"
TERMUX_HOST_PKGS="libwayland-cross-scanner"
SYSROOT="$BUILD/termux"
TPREFIX="$SYSROOT/data/data/com.termux/files/usr"

test -d "$TPREFIX/lib"

# --- stage 3: the driver --------------------------------------------------------------------------
GRALLOC_DEPS=
if [ "${GRALLOC:-1}" != 0 ]; then
   GRALLOC_DEPS="$BUILD/gralloc"
   rm -rf "$GRALLOC_DEPS"
   mkdir -p "$GRALLOC_DEPS"
   cp -r android/gralloc/include android/gralloc/abi_override "$GRALLOC_DEPS/"
   python3 android/gralloc/mkstubs.py "$BIN/aarch64-linux-android31-clang" "$GRALLOC_DEPS/libs-a12"
fi

cat > "$BUILD/cross.ini" <<EOF
[binaries]
c = '$BIN/aarch64-linux-android31-clang'
cpp = '$BIN/aarch64-linux-android31-clang++'
ar = '$BIN/llvm-ar'
strip = '$BIN/llvm-strip'
pkg-config = '$(command -v pkg-config)'

[properties]
cpp_link_args = ['-static-libstdc++']
sys_root = '$SYSROOT'
pkg_config_libdir = ['$TPREFIX/lib/pkgconfig', '$TPREFIX/share/pkgconfig']

[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'
EOF

if [ ! -f "$BUILD/build.ninja" ]; then
   # The options of build.sh plus the Wayland platform. android-strict=false (as in build.sh) is
   # required: strict mode hides VK_KHR_wayland_surface.
   meson setup "$BUILD" --cross-file "$BUILD/cross.ini" \
      -Dbuildtype=release -Db_ndebug=true \
      -Dplatforms=android,x11 -Dplatform-sdk-version=31 -Dandroid-stub=true -Dandroid-strict=false \
      -Dandroid-libbacktrace=disabled \
      -Dvulkan-drivers=panfrost -Dgallium-drivers= -Dvulkan-layers= -Dtools= -Dvideo-codecs= \
      -Dxclipse-gralloc-deps="$GRALLOC_DEPS" \
      -Dmesa-clc=system -Dprecomp-compiler=system \
      -Dllvm=disabled -Dspirv-tools=disabled -Dzstd=disabled -Dlmsensors=disabled -Dperfetto=false \
      -Dglx=disabled -Dgbm=disabled -Degl=disabled -Dgles1=disabled -Dgles2=disabled \
      -Dallow-fallback-for=libdrm,perfetto --force-fallback-for=expat,libdrm,zlib \
      -Dlibdrm:default_library=static -Dexpat:default_library=static -Dzlib:default_library=static
else
   meson configure "$BUILD" -Dxclipse-gralloc-deps="$GRALLOC_DEPS"
fi

ninja -j8 -C "$BUILD" src/panfrost/vulkan/libvulkan_panfrost.so

