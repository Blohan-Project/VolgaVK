set -e
t=android-ndk-r27c/shader-tools/linux-x86_64
for s in vert frag;do
 $t/glslc --target-env=vulkan1.0 src/cube.$s -o $s.spv
 $t/spirv-val --target-env vulkan1.0 $s.spv
 echo "static const uint32_t ${s}Code[] =" >src/$s.h
 $t/glslc -mfmt=c src/cube.$s -o - >>src/$s.h
 echo ';' >>src/$s.h
done
