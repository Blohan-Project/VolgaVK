# AetherVK 0.4

Основа https://github.com/JimVulkan/mali-panvk/commit/f43437501d8cd8c0733327adaf87d818d86ce64b
Сохранены лицензии и уведомления Mesa. Варианты используют профиль Balanced по умолчанию. Основные изменения относительно 0.3 — сборка X11 с резервным выводом PutImage без SysV SHM, упаковка Wayland и GameHub, диагностика HAL и тест D3D11. Полноценная проверка на устройстве ещё требуется. Инструкция в smoke/README-RU.txt.

Linux x86_64. Установи зависимости из mali-panvk-main/README.md, dpkg-deb, patchelf, JDK 21 и SDK Android. Укажи ANDROID_NDK_HOME для NDK r29, добавь toolchains/llvm/prebuilt/linux-x86_64/bin из NDK в PATH для llvm-strip на этапе упаковки. Команды из корня проекта.

```bash
bash mali-panvk-main/build.sh
python3 tx.py
bash mali-panvk-main/build-x.sh
bash mali-panvk-main/build-wayland.sh
cp mali-panvk-main/dist/AetherVK-0.4-{Android,Wayland}.zip .
export BT=/path/to/android-sdk/build-tools/35.0.0
export API=/path/to/android-sdk/platforms/android-35/android.jar
export PASS="$(openssl rand -hex 24)"
bash probe/make.sh
python3 package4.py
(cd smoke && MINGW=/usr/x86_64-w64-mingw32 bash build.sh)
```

Для Windows-теста требуются clang, lld-link и заголовки и библиотеки MinGW-w64. Скрипты сборки требуют сети. Если Termux сменит версии пакетов, обнови termux-index и проверь совместимость. Скрипт APK создаёт собственную тестовую подпись. Ключи не включены.
