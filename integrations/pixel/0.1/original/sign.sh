set -eu
B=android-15
name=VolgaVK-Pixel-01.apk
$B/zipalign -f -P 16 4 unsigned.apk aligned.apk
if [ ! -e pixel.jks ];then keytool -genkeypair -keystore pixel.jks -storepass:env PASS -alias pixel -keyalg RSA -keysize 2048 -validity 3650 -dname "CN=VolgaVK Pixel Test";fi
$B/apksigner sign --ks pixel.jks --ks-pass env:PASS --out "$name" aligned.apk
$B/apksigner verify -v "$name" | head
$B/aapt dump badging "$name" |grep -E "^package:|^application-label:|^launchable-activity"
