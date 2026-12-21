set -e
mkdir -p out lib/arm64-v8a
cp mesa/build-android/libvulkan_panfrost.so lib/arm64-v8a/
B=android-15
N=android-ndk-r27c
bash src/shaders.sh; python gen.py
A=android-35/android.jar
$N/shader-tools/linux-x86_64/glslc -mfmt=c src/test.comp -o code.inc
echo 'static const uint32_t shader[] =' >src/shader.h; cat code.inc >>src/shader.h;echo ';' >>src/shader.h
$N/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android31-clang++ -std=c++17 -shared -fPIC -O2 -s -fno-exceptions -nostdlib++ -Wl,-z,max-page-size=16384 -Wl,--no-undefined src/probe.cpp src/gfx.cpp -ldl -landroid -lm -o lib/arm64-v8a/libprobe.so
java -m jdk.compiler/com.sun.tools.javac.Main -source 8 -target 8 -bootclasspath "$B/core-lambda-stubs.jar:$A" -d out src/Main.java
$B/d8 --lib "$A" --min-api 31 --output . out/org/blohan/vkprobe/*.class
$B/aapt2 link -I "$A" --manifest src/AndroidManifest.xml -A assets -o raw.apk
python -c 'import zipfile,glob;z=zipfile.ZipFile("raw.apk","a",8);[z.write(x) for x in ["classes.dex"]+glob.glob("lib/arm64-v8a/*.so")];z.close()'
$B/zipalign -f 4 raw.apk aligned.apk
if [ ! -f probe.jks ];then keytool -genkeypair -keystore probe.jks -storepass "$PASS" -alias probe -keyalg RSA -keysize 2048 -validity 3650 -dname "CN=Blohan Test Probe";fi
APK=./AetherVK-Probe-081.apk
$B/apksigner sign --ks probe.jks --ks-pass env:PASS --out "$APK" aligned.apk
$B/apksigner verify -v "$APK"
$B/aapt dump badging "$APK" |head -9
