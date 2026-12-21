set -e
sed -e 's/b.viewType=VK_IMAGE_VIEW_TYPE_2D;/b.viewType=(size<=8?VK_IMAGE_VIEW_TYPE_2D_ARRAY:VK_IMAGE_VIEW_TYPE_2D);/' -e 's/bc=enabled.texture/ enabled.shaderStorageImageExtendedFormats=VK_TRUE;bc=enabled.texture/' -e '/ bool run(bool custom/i #include "decode.inc"' -e 's/TRY(init(custom));/TRY(init(custom));return decode(1)\&\&decode(2);/' src/gfx.cpp >verify.cpp
g++ -Ihost -Isrc -O2 verify.cpp -o verify -ldl
export LD_LIBRARY_PATH=$PWD/testlib/usr/lib/x86_64-linux-gnu VK_DRIVER_FILES=$PWD/testlib/usr/share/vulkan/icd.d/lvp_icd.json
./verify
