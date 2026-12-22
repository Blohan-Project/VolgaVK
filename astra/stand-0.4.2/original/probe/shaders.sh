#!/bin/bash
set -eu
cd "$(dirname "$0")"
for pair in work.comp:program scene.vert:vs scene.frag:fs; do
 file=${pair%:*}
 var=${pair#*:}
 glslangValidator -V "$file" -o /tmp/avk-$$.spv
 spirv-val /tmp/avk-$$.spv
 rm /tmp/avk-$$.spv
 out=$var.h
 if [ "$var" = program ];then out=work.h;fi
 glslangValidator -V "$file" --vn "$var" -o "$out"
done
