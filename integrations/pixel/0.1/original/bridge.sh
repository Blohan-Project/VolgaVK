set -eu
source ./env
for lib in libvolgapixel.so libadrenotools.so;do
 flag=""
 if [ "$lib" = libadrenotools.so ];then flag=-DSTUB;fi
 "$bin/aarch64-linux-android26-clang" -O2 -fPIC -shared -Wl,-Bsymbolic,--no-undefined,-z,max-page-size=16384,-soname,$lib $flag pixel_loader.c -o $lib -ldl -llog
done
"$bin/llvm-strip" native/libwinlator.so -o libwinlator.so
unzip -p VolgaVK072A.zip libvulkan_panfrost.so > libvulkan_panfrost.so
