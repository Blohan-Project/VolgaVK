# VolgaWin

**Experimental Winlator-based Android ARM64 emulator with integrated VolgaVK for Mali.**

[English](#english) | [Русский](#русский) | [VolgaVK driver / Драйвер](https://github.com/Blohan-Project/VolgaVK/tree/main)

## English

VolgaWin is the emulator project formerly called VolgaVK Pixel. The goal is a single Winlator-based application for compatible Mali GPUs, with VolgaVK integrated and a choice of graphics paths. The current base is Winlator Mali Bionic 1.2.1. Broad hardware compatibility is a goal, not a confirmed capability.

**Historical archived build (redistribution review pending):** Pixel 0.1, embeds VolgaVK 0.7.2A. [Historical APK, Lite kit, and build archive](https://github.com/Blohan-Project/VolgaVK/releases/tag/pixel-v0.1). Pixel 8 reached the guest desktop; input problems persist and no successful game or Vulkan Present is confirmed. POCO X6 Pro ran a BAT but not Portal. Existing APK labels, package ID, filenames and tags are unchanged. New emulator development and releases will use this branch.

## Русский

VolgaWin (ранее VolgaVK Pixel) — отдельное направление развития Winlator с интегрированным Vulkan-драйвером VolgaVK для Mali. Цель — один удобный эмулятор для разных совместимых смартфонов, не только Google Pixel. Это пока эксперимент, а не подтверждённая универсальная сборка.

### Текущий выпуск

- **Pixel 0.1** на базе Winlator Mali Bionic 1.2.1, встроен VolgaVK 0.7.2A.
- Wrapper использует штатный Vulkan, Wrapper-v2 — прямую загрузку VolgaVK. Сторонний Adrenotools отключён для проверки гипотезы о SIGILL на Android 17.
- [Архивный APK, Lite и оригинальный комплект сборки](https://github.com/Blohan-Project/VolgaVK/releases/tag/pixel-v0.1).
- [Исходники изменений и документация](integrations/pixel/0.1/), [история Pixel Start](integrations/pixel/start-072A/), [CHANGELOG](CHANGELOG.md).
- Подпись APK и SHA-256 проверены. На Pixel 8 открыт рабочий стол контейнера, но ввод через scrcpy остаётся проблемным. На POCO X6 Pro запустился BAT, но не Portal; другие EXE не тестировались. Игровые кадры, Vulkan Present и поддержка страниц 16 КБ не подтверждены. [Совместимость](COMPATIBILITY.md).

### Структура общего репозитория

| Ветка | Проект |
|---|---|
| [main](https://github.com/Blohan-Project/VolgaVK/tree/main) | VolgaVK — драйвер PanVK и диагностический Probe |
| [volgawin](https://github.com/Blohan-Project/VolgaVK/tree/volgawin) | VolgaWin — Winlator с интегрированным VolgaVK |
| [astra-0.6-updates](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates) | История исходных обновлений Астры |

Исторический релиз Pixel 0.1 сохранён с оригинальными файлами. Название VolgaWin относится к проекту и будущим выпускам; существующий APK не пересобран и не переименован.

### Авторство и лицензии / Attribution

Based on [Winlator Mali Bionic](https://github.com/GunaCharanTeja/WinlatorMali/tree/bionic-mali-1.2.1), Winlator by BrunoSX, GunaCharanTeja and contributors. The VolgaVK driver is based on Mesa/PanVK and JimVulkan/mali-panvk. Original component licenses and notices are preserved. See [source provenance and limitations](integrations/pixel/0.1/README.md), [original Winlator license](integrations/pixel/0.1/original/LICENSE) and [Mesa notices](current/mesa/THIRD_PARTY_NOTICES.md). The archive contains modified native sources and packaging tools, not the full corresponding source of all upstream APK binaries. Public distribution requires reviewing component licensing and source obligations.

## Public alpha status / Публичная альфа

This is an integration archive/development branch, not a recommended public driver release. Full APK corresponding source, component notices and public redistribution remain unverified. See [LICENSES](LICENSES.md) and [supplemental license texts](licenses/volgawin/). Driver/Probe testing and community contributions are described in [TESTING](TESTING.md), [CONTRIBUTING](CONTRIBUTING.md), and [RELEASES](RELEASES.md). No change in driver performance is claimed.

Ветка содержит историческую интеграцию; полные исходники и права распространения всех APK-компонентов требуют проверки. Для публичных тестов приоритет — VolgaVK и Probe. Игровой Present, стабильность и FPS не подтверждены.

## Release provenance / Проверка источников и релизов

[Release provenance](docs/RELEASE_PROVENANCE.md) records verified original source archives and asset hashes. [Publication gate](docs/PUBLICATION_GATE.md) and [VolgaWin component inventory](docs/VOLGAWIN_COMPONENTS.md) describe unresolved historical distribution constraints. Public repository opening remains subject to owner confirmation; no new driver version is implied.

[Сверка исходников и архивов](docs/RELEASE_PROVENANCE.md), [условия публикации](docs/PUBLICATION_GATE.md) и [состав VolgaWin](docs/VOLGAWIN_COMPONENTS.md). Текущая 0.7.2A/Probe 1.0.1 и исторические сборки различаются по степени проверки; оригинальные теги и бинарники сохранены.
