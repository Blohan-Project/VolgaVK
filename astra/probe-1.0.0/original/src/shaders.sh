set -e
t=android-ndk-r27c/shader-tools/linux-x86_64
for s in vert frag;do
 $t/glslc --target-env=vulkan1.0 src/cube.$s -o $s.spv
 $t/spirv-val --target-env vulkan1.0 $s.spv
 echo "static const uint32_t ${s}Code[] =" >src/$s.h
 $t/glslc -mfmt=c src/cube.$s -o - >>src/$s.h
 echo ';' >>src/$s.h
done

sed -n '/^#version/,/^END/{ /^END/!p; }' assets/atomic_barrier_sum_small.amber >atomic.comp
sed -n '/^#version/,/^END/{ /^END/!p; }' assets/read_xor64.amber >xor64.comp
for pair in xor64.comp:xor64 atomic.comp:atom env.frag:envCode;do
 f=${pair%:*}; name=${pair#*:}
 if [ "$f" = env.frag ];then f=src/$f;fi
 $t/glslc --target-env=vulkan1.0 "$f" -o "$name.spv"
 $t/spirv-val --target-env vulkan1.0 "$name.spv"
 echo "static const uint32_t $name[] =" >src/$name.h
 $t/glslc -mfmt=c "$f" -o - >>src/$name.h
 echo ';' >>src/$name.h
done
