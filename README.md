# VolgaVK

**Experimental public-alpha stage · Android ARM64 · Mali · based on Mesa PanVK**

[English](#english) · [Русский](#русский) · [Releases](RELEASES.md) · [Testing / Тестирование](TESTING.md)

## English

VolgaVK (formerly AetherVK) is an experimental Vulkan driver fork for Android/Mali, based on [Mesa PanVK](https://gitlab.freedesktop.org/mesa/mesa) and [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk). The project targets real game compatibility on compatible Mali devices, especially through Winlator/Vortek. It is **not** a new Vulkan implementation, Vulkan-conformant, or a replacement for Android's system driver.

### Testers and contributors wanted

We need more devices and reproducible results, including failures. Owners of Mali-based Android phones: run the standalone Probe first, then (if supported) test a game in your existing Winlator setup. Please [follow the test guide](TESTING.md) and report through [Issues](https://github.com/Blohan-Project/VolgaVK/issues/new/choose). Include exact device/GPU, Android, driver and emulator versions, steps, expected/actual result, and a redacted log. No root or ADB is needed for the standalone Probe.

Contributors are welcome for Android/kbase CSF, cache coherency, AFBC/gralloc, WSI/X11 and DXVK, texture-format regressions, test coverage and docs. See [CONTRIBUTING](CONTRIBUTING.md).

### Latest experimental builds

| Component | Version | Status |
|---|---|---|
| Driver | [0.7.2A](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.7.2A) | Extra cache invalidation; native offscreen test passed on POCO X6 Pro with driver identifier 072A. Portal fix, Vulkan Present and performance gains unverified. |
| Probe | [1.0.1](https://github.com/Blohan-Project/VolgaVK/releases/tag/probe-v1.0.1) | Android 12+ ARM64; offscreen rendering, CPU-posted preview; no ADB required. The native 072A report used Probe 1.0.0, not the exact renamed 1.0.1 APK. |
| VolgaWin | [Pixel 0.1 historical integration](integrations/pixel/0.1/) | Experimental Winlator fork. Desktop reached on Pixel 8; no successful game/Present confirmed. Distribution review pending; not the recommended public alpha download. |

[Compatibility and known issues](COMPATIBILITY.md) · [Build guide](BUILD.md) · [Release index](RELEASES.md) · [Changelog](CHANGELOG.md).

**Safety:** install Probe as a separate APK and import the driver ZIP only in a compatible emulator's custom-driver menu. Do not overwrite the system Vulkan driver, modify device firmware or root a phone for testing.

### Repository structure and provenance

`main`: driver, Probe and shared documentation. `volgawin`: emulator integration (former Pixel); `astra-0.6-updates` and `0.5-clean-preview`: preserved historical branches. Old tags and archives retain original names. Experimental releases are prereleases; no new release is implied by a documentation-only update.

The anchored upstream is JimVulkan/mali-panvk commit `f43437501d8cd8c0733327adaf87d818d86ce64b`. The Mesa/Panfrost/PanVK, JimVulkan, Khronos and other contributors retain authorship and copyrights. See [component licenses and attribution](LICENSES.md). [MIT](LICENSE) applies only to project-owned original portions; there is no blanket license covering the mixed repository. Public release of historical emulator integrations depends on completing their redistribution and source audit.

## Русский

VolgaVK (ранее AetherVK) — экспериментальный форк Vulkan-драйвера для Mali на Android ARM64, на базе Mesa PanVK и JimVulkan/mali-panvk. Цель — совместимость и стабильная отрисовка игр на совместимых Mali, в том числе через Winlator/Vortek. Это **не драйвер с нуля**, не сертифицированная реализация Vulkan и не замена штатного драйвера Android.

### Нужны тестировщики и разработчики

Нам не хватает физических устройств. Важны и успешные запуски, и вылеты, и артефакты. Если у вас Android с Mali, запустите [Probe](TESTING.md) без ADB, а затем при наличии совместимого Winlator проверьте игру. Оставьте [Issue](https://github.com/Blohan-Project/VolgaVK/issues/new/choose) с моделью телефона, GPU, Android, точной версией драйвера/эмулятора, шагами, ожидаемым и реальным результатом, очищенным от личных данных логом.

Приглашаем разработчиков для диагностики Android/kbase CSF, когерентности памяти, AFBC/gralloc, WSI/X11/DXVK, текстурных форматов, тестов и документации. [Как помочь проекту](CONTRIBUTING.md).

### Что проверено

- **[0.7.2A](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.7.2A)** — дополнительная инвалидация кэшей (`implicit_others_inv`); нативный оффскрин-тест POCO X6 Pro с идентификатором 072A прошёл. Исправление Portal, реальный Present и прирост FPS не доказаны.
- **[Probe 1.0.1](https://github.com/Blohan-Project/VolgaVK/releases/tag/probe-v1.0.1)** — Android 12+ ARM64, автономная диагностика без ADB. Проверенный отчёт получен на Probe 1.0.0; точный APK 1.0.1 отдельно не подтверждён. Preview через CPU не равен Vulkan Present.
- **VolgaWin (ранее Pixel 0.1)** — экспериментальная интеграция Winlator. На Pixel 8 открывался рабочий стол; успешная отрисовка игры не подтверждена. Публичное распространение исторических пакетов требует отдельной проверки лицензий и соответствующих исходников.
- Профили `VOLGAVK_PROFILE=base|diag|noafbc`; прежний `AETHERVK_PROFILE` поддерживается.

Не меняйте системный Vulkan, не прошивайте устройство ради теста. Установка Probe отдельно; ZIP драйвера импортируется целиком через меню Vortek совместимой сборки Winlator.

[Совместимость и баги](COMPATIBILITY.md) · [Сборка](BUILD.md) · [Установка и логи](TESTING.md) · [Релизы](RELEASES.md) · [История](CHANGELOG.md) · [Лицензии](LICENSES.md).

### Ветки

`main` — VolgaVK и Probe; `volgawin` — интеграция VolgaWin; `astra-0.6-updates`, `0.5-clean-preview` — исторические архивы. Старые версии и теги не переписываются. Релизы экспериментальные. Документация не означает выхода новой версии драйвера.

[MIT](LICENSE) распространяется только на оригинальные части проекта. Чужие файлы сохраняют собственные лицензии. Авторство и права принадлежат участникам Mesa/Panfrost/PanVK, JimVulkan, Khronos и других upstream-проектов. [Карта лицензий](LICENSES.md).

## Release provenance / Проверка источников и релизов

[Release provenance](docs/RELEASE_PROVENANCE.md) records verified original source archives and asset hashes. [Publication gate](docs/PUBLICATION_GATE.md) and [VolgaWin component inventory](docs/VOLGAWIN_COMPONENTS.md) describe unresolved historical distribution constraints. Public repository opening remains subject to owner confirmation; no new driver version is implied.

[Сверка исходников и архивов](docs/RELEASE_PROVENANCE.md), [условия публикации](docs/PUBLICATION_GATE.md) и [состав VolgaWin](docs/VOLGAWIN_COMPONENTS.md). Текущая 0.7.2A/Probe 1.0.1 и исторические сборки различаются по степени проверки; оригинальные теги и бинарники сохранены.
