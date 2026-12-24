# Build guide / Инструкция сборки

This is the recipe from the archived sources, not a certification of a fresh independent build. / Это инструкция по исходникам, а не подтверждение независимой пересборки.

## Driver 0.7.2A / Драйвер

Linux x86-64 (WSL can work), Android NDK r27c (API 31, ARM64); use a clean source checkout of `main/current/mesa`. The exact historical package is linked in [RELEASES](RELEASES.md). Follow [compile.sh](current/mesa/compile.sh) and upstream notes in [Mesa README](current/mesa/README.md). Upstream NDK recommendations can differ; the VolgaVK archive specifies r27c.

Prerequisites / Зависимости:
- Meson, Ninja, Python 3 with Mako, packaging, PyYAML, pkg-config, glslangValidator.
- LLVM, Clang, libclc and SPIR-V LLVM translator development packages from the same LLVM major version. See script comments for Ubuntu package names; don't mix versions.
- Android NDK with the Linux x86-64 toolchain and aarch64-linux-android31-clang. Build dependencies may be fetched by Meson; review them before network builds.

```sh
cd current
bash mesa/compile.sh /absolute/path/to/android-ndk-r27c
```

The script builds host compiler tools first, then cross-compiles the Android driver and packages it into `current/mesa/dist/`. Do not copy a custom HAL into /system or vendor. To test different build profiles, use separate build directories and record settings. `GRALLOC=0` disables the libui gralloc backend; it is not a universal fix.

Скрипт сначала собирает host-инструменты, затем ARM64 .so и ZIP. Результат находится в `current/mesa/dist/`. Проверяйте выходной ZIP, его SHA-256, ELF ARM64 и наличие лицензий/notice. Не утверждайте, что сборка эквивалентна опубликованной, пока хэши не совпали. Никакой прошивки телефона.

## Probe 1.0.1

See [original instructions](current/probe/README.txt), [build script](current/probe/build.sh). Linux, JDK 21, Python 3, Android SDK Build Tools 35, platform android-35, NDK r27c including shader-tools. The original script resolves tools relative to the working directory: `android-15/` (Build Tools), `android-35/android.jar`, `android-ndk-r27c/`. Use authorized SDK/NDK installations or local symlinks to those locations. Ensure the adapter and Vulkan headers required by source are present before building.

```sh
cd current/probe
mkdir -p lib/arm64-v8a
cp /path/to/verified/libvulkan_panfrost.so lib/arm64-v8a/
# Set PASS privately for your own local keystore, never commit it.
bash build.sh
```

The driver library is omitted from Git; obtain it from your own build or the matching verified 072A release, not a differently versioned binary. Script creates a local `probe.jks` if absent, signs APK independently; a different key cannot update the official APK with the same application ID. Do not commit keys, passwords or build outputs whose provenance is unverified. An independently signed result is not the official release. Check APK signature, ABI, embedded driver and test report.

Для пробника скопируйте точно совпадающую библиотеку 072A либо свою сборку с указанной ревизией. Сохраните пароль и keystore исключительно локально, не передавайте их в Issues. После сборки установите APK на тестовое устройство; проверьте [TESTING](TESTING.md).

## VolgaWin

The [historical integration instructions](integrations/pixel/0.1/) describe Pixel 0.1. They are archived, not an independently verified build recipe. The original pack.py has a known missing license-file path; upstream Java/Dex/runtime binaries are not full corresponding sources. Do not distribute or claim reproducibility pending the licensing/source review.

Интеграция VolgaWin находится в ветке `volgawin`. Не используйте исторический APK как рекомендуемый публичный релиз драйвера. Самостоятельная пересборка не подтверждена.

## Historical 0.4 build / Архивная инструкция 0.4

The old instruction, unchanged, is preserved in [docs/HISTORICAL_BUILD_0.4.md](docs/HISTORICAL_BUILD_0.4.md); it is not for 0.7.2A.
