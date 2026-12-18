set -eu
clang --target=x86_64-w64-windows-gnu --sysroot="$MINGW" -O2 -ffreestanding -fno-stack-protector -c smoke.c -o smoke.obj
lld-link /entry:entry /subsystem:windows /nodefaultlib /out:AetherVK-D3D11.exe smoke.obj "$MINGW"/lib/lib{user32,kernel32,dxguid,uuid}.a
