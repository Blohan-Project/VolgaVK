# AetherVK 0.6.5 · MT6897 / Vortek

Патч целиком для чистой базы JimVulkan. Версия 0.6.2 уже включена.
Для сборки нужны зависимости базового проекта, Linux x86_64, NDK r29, Python 3 и readelf. Укажите ANDROID_NDK_HOME.

```sh
D="$PWD"
git clone https://github.com/JimVulkan/mali-panvk.git mesa-vortek
cd mesa-vortek
git checkout --detach f43437501d8cd8c0733327adaf87d818d86ce64b
git apply --check "$D/AetherVK-0.6.5.patch"
git apply "$D/AetherVK-0.6.5.patch"
python3 "$D/test.py" src/panfrost/lib/kmod/kbase_kmod.c
bash build.sh "$ANDROID_NDK_HOME"
python3 "$D/package.py" build-android/libvulkan_panfrost.so "$D/AetherVK065.zip"
```

Для проверки декодера на CPU выполните из каталога Mesa
```sh
python3 "$D/test_bc.py" src/compiler/glsl/bc_decoder.glsl
```

0.6.5 включает исправления синхронизации из 0.6.4. На PAN_ARCH 11 с профилем PANVK_BC_EMU_ALL декодирует BC1–3 в RGBA8 без промежуточного ASTC. Нативные форматы не переключаются. У скрытой плоскости теперь 64 байта на полный блок 4×4 вместо 16 до выравнивания. Возможны рост расхода памяти и снижение FPS. На MT6897 не проверено. Причина артефактов Portal не установлена.
