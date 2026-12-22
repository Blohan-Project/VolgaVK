#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
: "${ANDROID_NDK_HOME:?}" "${BT:?}" "${API:?}" "${DRIVER:?}" "${KEYSTORE:?}" "${PASS:?}"
umask 077
GL="$ANDROID_NDK_HOME/shader-tools/linux-x86_64/glslc"
CC="$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android31-clang"
mkdir -p stand-build/{assets,shaders,lib/arm64-v8a,classes,dex}
"$GL" --target-env=vulkan1.1 -O cube.vert -o stand-build/shaders/cube.vert.spv
"$GL" --target-env=vulkan1.1 -O cube.frag -o stand-build/shaders/cube.frag.spv
python3 - <<'PY'
import struct
from pathlib import Path
for ext,name in [('vert','cube_vs'),('frag','cube_fs')]:
 p=Path('stand-build/shaders')/f'cube.{ext}.spv'
 b=p.read_bytes();assert len(b)%4==0
 w=struct.unpack('<'+str(len(b)//4)+'I',b);assert w[0]==0x07230203
 lines=[','.join(f'0x{x:08x}u' for x in w[i:i+8]) for i in range(0,len(w),8)]
 (p.parent/(name+'.h')).write_text('#pragma once\nstatic const uint32_t '+name+'[]={\n'+',\n'.join(lines)+'\n};\n')
PY
"$CC" -I../mali-panvk-main/include/android_stub -Istand-build/shaders -O2 -Werror -Wall -Wextra -Wno-unused-parameter -gline-tables-only -Wl,-z,max-page-size=16384 -shared -fPIC probe.c present.c trace.c -ldl -landroid -llog -o stand-build/lib/arm64-v8a/libprobe.so
java -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -bootclasspath "$API:$BT/core-lambda-stubs.jar" -d stand-build/classes Main.java
mapfile -t classes < <(find stand-build/classes -name '*.class' | sort)
"$BT/d8" --min-api 31 --lib "$API" --output stand-build/dex "${classes[@]}"
"$BT/aapt2" compile --dir res -o stand-build/resources.zip
"$BT/aapt2" link -I "$API" --manifest AndroidManifest.xml -o stand-build/unsigned.apk stand-build/resources.zip
cp "$DRIVER" stand-build/lib/arm64-v8a/libvulkan_panfrost.so
cp ../mali-panvk-main/android/NOTICE.txt stand-build/assets/
cp stand-build/dex/classes.dex stand-build/classes.dex
(cd stand-build; zip -q unsigned.apk classes.dex lib/arm64-v8a/*.so assets/NOTICE.txt)
"$BT/zipalign" -f -P 16 4 stand-build/unsigned.apk stand-build/aligned.apk
"$BT/apksigner" sign --ks "$KEYSTORE" --ks-pass env:PASS --out ../AetherVK-Stand-0.4.1-arm64.apk stand-build/aligned.apk
"$BT/apksigner" verify --verbose ../AetherVK-Stand-0.4.1-arm64.apk
"$BT/zipalign" -c -P 16 4 ../AetherVK-Stand-0.4.1-arm64.apk
