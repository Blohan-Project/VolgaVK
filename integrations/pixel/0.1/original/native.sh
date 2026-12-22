set -e
ndk=$PWD/android-ndk-r27c
cmake -S work/cpp -B native -G Ninja -DCMAKE_TOOLCHAIN_FILE=$ndk/build/cmake/android.toolchain.cmake -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DCMAKE_BUILD_TYPE=Release -DANDROID_STL=c++_static -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" -DCMAKE_POLICY_VERSION_MINIMUM=3.5
ninja -C native -j6 winlator
