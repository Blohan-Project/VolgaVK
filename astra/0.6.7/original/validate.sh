#!/bin/bash
set -eu
out="$1"
mkdir -p "$out"
for v in u32x4 eac bc3 r8sn rg8sn f16 astc eac_r unorm8; do
  def=BC_OUT_${v^^}
  case $v in r8sn) def=PANVK_BC4_SNORM;; rg8sn) def=PANVK_BC5_SNORM;; esac
  for d in '' _3d;do
    opt=;if [[ "$d" ]];then opt=-DBC_3D;fi
    f="$out/bc_decoder_${v}${d}"
    glslangValidator --quiet -V -S comp -D$def -DBC_TABLES_BUFFER $opt -o "$f.spv" src/compiler/glsl/bc_decoder.glsl
    spirv-val "$f.spv"
    spirv-dis "$f.spv" > "$f.asm"
    grep -q 'OpMemberDecorate %push_constants 5 Offset 28' "$f.asm"
    if grep -q 'OpMemberDecorate %push_constants 6 Offset' "$f.asm";then exit 1;fi
    case $v in r8sn) grep -q 'OpTypeImage .* 2 R8Snorm$' "$f.asm";; rg8sn) grep -q 'OpTypeImage .* 2 Rg8Snorm$' "$f.asm";; esac
    glslangValidator --quiet -V -S comp -x -D$def -DBC_TABLES_BUFFER $opt -o "${f}_spv.h" src/compiler/glsl/bc_decoder.glsl
    echo "$v$d OK"
  done
done
