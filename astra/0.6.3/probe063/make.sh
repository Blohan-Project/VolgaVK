#!/bin/bash
set -eu
cd "$(dirname "$0")"
BT=${BT:-../android-15}
API=${API:-../android-35/android.jar}
NDK=${ANDROID_NDK_HOME:-../android-ndk-r29}
DRIVER=${DRIVER:-../vortek062/libvulkan_panfrost.so}
mkdir -p lib/arm64-v8a classes
rm -f unsigned.apk
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android31-clang" -I../mali-panvk-main/include/android_stub -O2 -shared -fPIC -Wall -Werror probe.c -ldl -landroid -o lib/arm64-v8a/libprobe.so
java -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -bootclasspath "$API:$BT/core-lambda-stubs.jar" -d classes Main.java ZipCheck.java
"$BT/d8" --min-api 31 --lib "$API" --output . classes/org/aethervk/probe/*.class
"$BT/aapt2" link -I "$API" --manifest AndroidManifest.xml -o unsigned.apk
cp "$DRIVER" lib/arm64-v8a/
mkdir -p assets
cp ../mali-panvk-main/android/NOTICE.txt assets/
zip -q unsigned.apk classes.dex lib/arm64-v8a/*.so assets/NOTICE.txt assets/meta.json
"$BT/zipalign" -f -P 16 4 unsigned.apk aligned.apk
if [ ! -e local.p12 ]; then
 keytool -genkeypair -alias test -keystore local.p12 -storepass "$PASS" -keyalg RSA -keysize 3072 -validity 3650 -dname CN=AetherVK
fi
"$BT/apksigner" sign --ks local.p12 --ks-pass env:PASS --out ../AetherVK-Test-0.6.3.apk aligned.apk
"$BT/apksigner" verify --verbose ../AetherVK-Test-0.6.3.apk
