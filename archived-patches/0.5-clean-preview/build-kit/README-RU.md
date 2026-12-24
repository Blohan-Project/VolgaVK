# AetherVK 0.5-clean

База https://github.com/JimVulkan/mali-panvk/commit/f43437501d8cd8c0733327adaf87d818d86ce64b
В комплект входят снимок исходников jim.tgz, патч, кеш архивов Meson и пакеты ARM64 из Termux main. Распаковываются локально. Скрипт не устанавливает их в систему.

Нужны Linux x86_64 или WSL2 на файловой системе Linux, JDK не нужен. Подготовь Android NDK r29, GCC/G++, Git, dpkg-deb, pkg-config, patchelf, curl, Meson 1.12.1, Ninja, Python 3 с mako, ply, packaging и PyYAML, glslangValidator, flex, bison. Для host нужны LLVM, Clang, libclang-cpp, libclc и LLVM SPIR-V Translator одной основной версии с dev-пакетами, здесь использована 19. Нужны заголовки SPIRV-Tools и библиотеки host. Используй чистый каталог, не внутри другого git-репозитория.

```bash
tar xf AetherVK-0.5-clean-build.tar.gz
cd kit05
export ANDROID_NDK_HOME="$HOME/Android/Sdk/ndk/29.0.14206865"
bash build.sh
```

Укажи свой абсолютный путь к NDK. Выход AetherVK-0.5-clean.zip. Для повторной сборки начни в новом каталоге. Штатный upstream build.sh не включает XCB. Наш скрипт задаёт platforms=android,x11 и -DAETHERVK_WINLATOR=1. При сборке без этого флага сохраняется прежний выбор X11 fallback и SysV SHM. Библиотеки в ZIP должны оставаться вместе. Загрузчик должен поддерживать Bionic arm64 и дополнительные .so рядом с драйвером.

## Один запуск на MT6897

Выбери один контейнер оригинального Winlator и ту же Euro Truck Simulator 2008. Запиши версию Winlator, DXVK, Wine и разрешение. Импортируй ZIP через менеджер GPU-драйверов, выбери AetherVK-0.5-clean и DXVK, полностью перезапусти контейнер. Не меняй другие параметры и не ставь архив через recovery. При невозможности импорта запиши ошибку и остановись.

Создай пустой каталог D:\AVK05 в доступном для записи диске контейнера. В настройках контейнера добавь переменные по одной, без кавычек.

```
DXVK_LOG_LEVEL=debug
DXVK_LOG_PATH=D:\AVK05
DXVK_HUD=devinfo,fps
PANVK_DEBUG=startup
```

При наличии ADB начни запись на ПК до старта контейнера. После вылета нажми Ctrl+C.

```powershell
adb logcat -v threadtime -b main -b system -b crash -T 1 > avk05-logcat.txt
```

Запусти игру в режиме DirectX, если она даёт выбор. При OpenGL DXVK не участвует. Запиши, дошло ли до меню или до езды, что показал HUD, закрылась игра или весь рабочий стол, время вылета. До второго запуска скопируй все файлы D:\AVK05, журнал Winlator, свежие Documents/Winlator/trace/box64-*.txt и при наличии avk05-logcat.txt. Удали личные данные перед отправкой. При пустом D:\AVK05 всё равно нужен журнал контейнера. Отсутствие файла не доказывает сбой Vulkan. Нужны строки с адаптером, первой ошибкой и контекстом перед ней. После проверки убери переменные и при необходимости верни System.

Профиль сохраняет стандартное имя PanVK и сведения Mesa в Vulkan. Не ожидай строки AetherVK в driverInfo. Метка 0.5-clean относится к ZIP. Старый APK 0.4 зависит от удалённого aetherProfileV1 и для этой проверки не подходит.
