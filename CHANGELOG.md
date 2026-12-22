# VolgaVK changelog / История версий

## Pixel 0.1 (драйвер 0.7.2A) — 22.12.2026

- Winlator Mali Bionic 1.2.1: отключена сторонняя загрузка через Adrenotools, новый нативный компонент и заглушка; Wrapper-v2 загружает встроенный ICD напрямую, обычный Wrapper сохраняет System.
- Отдельный пакет com.volgavk.testx; один APK, Lite-дельта для исходного Standard, архив изменённой нативной части и сборочных скриптов.
- Диагностика локально через ADB. Подпись APK v2, SHA-256, 112 JNI-экспортов, встроенный драйвер и структура Lite проверены; устройство не тестировалось.
- Ограничение страниц 4 КБ у ICD/Wrapper, 16 КБ не подтверждены. Это новая интеграция, не улучшение рендера или FPS драйвера. [Исходники и результаты проверки](integrations/pixel/0.1/).

## Pixel Start (драйвер 0.7.2A) — 22.12.2026

- Комплект Windows/ADB для установки оригинального Winlator Mali Bionic 1.2.1 и импорта драйвера, с проверкой SHA-256 и локальным отчётом.
- Исторический диагностический комплект: совместимость Android 17 не подтверждена; Winlator Mali падал до запуска игры. [Исходные скрипты](integrations/pixel/start-072A/).

## 0.7.2A EXP / Probe 1.0.1

- Project renamed from AetherVK to VolgaVK; diagnostic labels and profile variable renamed with backward compatibility.
- Enables `implicit_others_inv` as a cache coherency diagnostic. No verified Portal fix, Vulkan conformance or FPS gain.
- Probe 1.0.1 embeds exactly the 0.7.2A packaged binary, supports both stock and custom modes, and exports reports without ADB.
- Includes perspective, blend/depth/discard, texture copying, BC formats, D24S8/D32S8, MSAA, cubemap, render-to-texture, dynamic geometry and two adapted Khronos CTS cases. Software Vulkan tests reported by Astra; latest build still requires Mali validation.

**На русском:** переименование, диагностическая инвалидация кэшей, Probe без ADB. Архивы проверены, встроенная библиотека совпала с драйвером. Полноценного теста новой версии на Mali ещё нет.

## Prior versions / Ранние версии

[Полная история обновлений Астры](https://github.com/Blohan-Project/VolgaVK/blob/astra-0.6-updates/CHANGELOG.md) • [Archive](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates/astra)


