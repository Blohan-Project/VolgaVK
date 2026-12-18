#!/bin/bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cc -Wall -Werror mali-panvk-main/test_aether.c -o "$tmp/policy"
"$tmp/policy"
PYTHONPYCACHEPREFIX="$tmp" python3 -m py_compile tx.py package4.py mali-panvk-main/android/package*.py
for f in probe/*.sh smoke/*.sh mali-panvk-main/build*.sh; do bash -n "$f"; done
