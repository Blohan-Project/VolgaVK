#!/bin/bash
# AetherVK 0.5-clean, Android arm64 API 31, XCB
set -euo pipefail
cd "$(dirname "$0")"
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to the absolute NDK r29 path}"
sha256sum -c SHA256SUMS
mkdir mali-panvk-main
tar -xzf jim.tgz --strip-components=1 -C mali-panvk-main
for p in tx/*.deb; do
  mkdir -p mali-panvk-main/build-x/termux
  dpkg-deb -x "$p" mali-panvk-main/build-x/termux
done
cp -r packagecache mali-panvk-main/subprojects/
cd mali-panvk-main
git apply --check ../AetherVK-0.5-clean.patch
git apply ../AetherVK-0.5-clean.patch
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

BUILD="build-x"
mkdir -p "$BUILD"
BUILD="$(cd "$BUILD" && pwd)"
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
c_args = ['-DAETHERVK_WINLATOR=1']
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

cd ..
PATH="$BIN:$PATH" python3 package.py
