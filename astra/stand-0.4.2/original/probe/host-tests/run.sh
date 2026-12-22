#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME and build the Android stand first}"
ndk="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include"
d="$(mktemp -d)"
trap 'rm -rf "$d"' EXIT
cp "$ndk/jni.h" "$d/"
python3 - "$d" <<'PY'
from pathlib import Path
import sys
s=Path('../present.c').read_text()
s=s.replace('"libvulkan.so"','"libvulkan.so.1"')
s=s.replace('VK_KHR_ANDROID_SURFACE_EXTENSION_NAME','VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME')
s=s.replace('I(CreateAndroidSurfaceKHR);','I(CreateHeadlessSurfaceEXT);').replace(
'VkAndroidSurfaceCreateInfoKHR asi={T(ANDROID_SURFACE_CREATE_INFO_KHR),.window=window};',
'VkHeadlessSurfaceCreateInfoEXT asi={T(HEADLESS_SURFACE_CREATE_INFO_EXT)};').replace('OK(CreateAndroidSurfaceKHR,','OK(CreateHeadlessSurfaceEXT,')
(Path(sys.argv[1])/'present.c').write_text(s)
(Path(sys.argv[1])/'probe.c').write_text(Path('../probe.c').read_text().replace('"libvulkan.so"','"libvulkan.so.1"'))
PY
cc -std=gnu11 -O2 -I"$d" -Ishim -I../../mali-panvk-main/include -I.. -I../stand-build/shaders host_main.c "$d/present.c" ../trace.c -ldl -o "$d/test"
cc -std=gnu11 -O2 -I"$d" trace_test.c -o "$d/trace"
cc -std=gnu11 -O2 -I"$d" -I../../mali-panvk-main/include -I.. submit_host.c "$d/probe.c" ../trace.c -ldl -o "$d/submit"
ulimit -c 0
"$d/trace"
"$d/test"
"$d/test" screen
"$d/submit"
