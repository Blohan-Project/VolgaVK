set -e
g++ -Ihost -std=c++17 -O2 src/gfx.cpp -o cpu -ldl
export LD_LIBRARY_PATH=$PWD/host/usr/lib/x86_64-linux-gnu VK_DRIVER_FILES=$PWD/host/usr/share/vulkan/icd.d/lvp_icd.json VK_LAYER_PATH=$PWD/host/usr/share/vulkan/explicit_layer.d VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
./cpu >hostlog 2>&1
