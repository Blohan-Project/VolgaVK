#!/bin/bash
set -eu
cd "$(dirname "$0")"
f=mali-panvk-main/src/panfrost/lib/kmod/aethervk.h
trap 'sed -i "s/AETHER_DEFAULT 2/AETHER_DEFAULT 1/" "$f"' EXIT
for n in 2 1; do
 sed -i "s/^#define AETHER_DEFAULT [12]/#define AETHER_DEFAULT $n/" "$f"
 ./mali-panvk-main/build.sh
done
cp mali-panvk-main/dist/AetherVK-0.3-Mali*.zip .
