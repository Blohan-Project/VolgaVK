# VolgaVK

**Experimental Alpha • Android ARM64 • Mali PanVK**

[English](#english) | [Русский](#русский)

## English

VolgaVK (formerly AetherVK) is an experimental Android Vulkan driver based on [Mesa PanVK](https://gitlab.freedesktop.org/mesa/mesa) and [JimVulkan/mali-panvk](https://github.com/JimVulkan/mali-panvk). It is not a new Vulkan implementation from scratch, is not Vulkan-conformant, and is not a replacement for the stock Android driver.

### Projects in this repository

- `main`: VolgaVK driver and Probe.
- [**VolgaWin**](https://github.com/Blohan-Project/VolgaVK/tree/volgawin): separate development branch for the Winlator-based Mali emulator (formerly Pixel). Existing Pixel releases remain available.

### Latest experimental build

- **0.7.2A:** enables additional cache invalidation (`implicit_others_inv`). Probe 1.0.0 passed the native POCO X6 Pro tests with a driver identifying as 072A. Fixing Portal's artifacts remains unverified.
- **Probe 1.0.1:** Android 12+ ARM64 standalone app, no ADB required. Select Both, wait for END and export the report. The probe is an offscreen test with CPU-posted preview, not a Winlator or Vulkan WSI test.
- **[Pixel 0.1](integrations/pixel/0.1/):** experimental Winlator Mali Bionic integration for Pixel (especially Android 17), embeds the same 0.7.2A driver. [APK, Lite and build kit](https://github.com/Blohan-Project/VolgaVK/releases/tag/pixel-v0.1). Pixel 8 reached the guest desktop; no successful game or Vulkan Present confirmed.
- Profiles: `VOLGAVK_PROFILE=base|diag|noafbc`; legacy `AETHERVK_PROFILE` is accepted.

### Installation and development
- Winlator: import the driver ZIP in the supported Vortek driver menu and restart the container; exact frontend support varies.
- Probe: install the APK separately. Never overwrite Android's system Vulkan driver.
- Full current sources: [current/](current/), [build instructions](current/README.md). The historical 0.4 tree remains unchanged.
- See [compatibility and known issues](COMPATIBILITY.md), [changelog](CHANGELOG.md), and [GitHub Releases](https://github.com/Blohan-Project/VolgaVK/releases) for verified packaged files as they become available.

### Attribution and licenses

Mesa, Panfrost/PanVK, and JimVulkan contributors retain authorship and copyrights. The base is JimVulkan/mali-panvk at `f43437501d8cd8c0733327adaf87d818d86ce64b`. Source files retain their original licenses; much of Mesa is MIT, but individual components carry other licenses. See [third-party notices](current/mesa/THIRD_PARTY_NOTICES.md) and the licenses in the source tree. The two adapted Probe tests derive from [Khronos VK-GL-CTS](https://github.com/KhronosGroup/VK-GL-CTS) (Apache-2.0); running them is not conformance certification.

## Русский

VolgaVK (ранее AetherVK) — экспериментальная сборка Vulkan для Android ARM64 на базе Mesa PanVK и JimVulkan/mali-panvk. Это не драйвер с нуля и не сертифицированная реализация Vulkan. Не заменяйте системный драйвер Android.

### Проекты в репозитории

- `main`: VolgaVK, Vulkan-драйвер и Probe.
- [**VolgaWin**](https://github.com/Blohan-Project/VolgaVK/tree/volgawin): отдельная ветка Winlator с интегрированным VolgaVK для Mali, ранее VolgaVK Pixel. Старые релизы сохранены.

### Текущая тестовая версия

- **0.7.2A** включает дополнительную инвалидацию кэшей (`implicit_others_inv`); Probe 1.0.0 с драйвером 072A прошёл нативные тесты на POCO X6 Pro; исправление артефактов Portal пока не доказано.
- **Probe 1.0.1** работает без ADB: выберите «Оба», дождитесь END, сохраните отчёт. Рендер вне экрана и превью через CPU, без проверки Winlator/WSI.
- **[Pixel 0.1](integrations/pixel/0.1/):** тестовый Winlator Mali Bionic с отдельной загрузкой VolgaVK 0.7.2A, прежде всего для Pixel 8 на Android 17. [APK, Lite и комплект сборки](https://github.com/Blohan-Project/VolgaVK/releases/tag/pixel-v0.1). На Pixel 8 открыт рабочий стол контейнера; успешный запуск игры и Vulkan Present не подтверждены.
- Профили: `VOLGAVK_PROFILE=base|diag|noafbc`; старая переменная `AETHERVK_PROFILE` поддерживается для совместимости.

### Использование

Актуальные исходники: [current/](current/), [инструкция сборки](current/README.md). Старое дерево 0.4 сохранено.

Импортируйте ZIP драйвера в меню Vortek совместимого Winlator, перезапустите контейнер. Probe устанавливается отдельным APK. Смотрите [таблицу совместимости и известных проблем](COMPATIBILITY.md), [историю изменений](CHANGELOG.md) и [Releases](https://github.com/Blohan-Project/VolgaVK/releases).

Исходная база и авторство: Mesa, Panfrost/PanVK и JimVulkan. Лицензии каждого файла сохранены; [уведомления](current/mesa/THIRD_PARTY_NOTICES.md). Два адаптированных сценария Probe из Khronos VK-GL-CTS используют Apache-2.0, но это не сертификация Vulkan.

### История
Ранние сборки и инструкции сохранены с исходными названиями. Ветка [astra-0.6-updates](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates) содержит архив обновлений Астры. Старые теги v0.1, v0.3, v0.4 сохранены.

