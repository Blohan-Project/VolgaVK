# VolgaWin changelog / История версий

## Уточнение происхождения исходников и релизов — 24.12.2026

- Сверены 16 оригинальных source-архивов и 37 выпущенных файлов, добавлены точное дерево Mesa 0.7.1 и сборочные скрипты 0.5-clean в архивные ветки. Актуальные внутренние ссылки заменены ссылками на GitHub.
- Добавлены машинный манифест происхождения, проверка SHA/CRC, уточнение лицензий и блокеры полной публикации VolgaWin. Без изменения существующих кодовых ревизий и бинарников.

## Лицензирование — 24.12.2026

- Владелец утвердил MIT для оригинального кода проекта. Добавлены LICENSE с ограниченной областью и notice для будущих сборок Probe; чужие лицензии и архивные бинарники не изменены.

## Подготовка документации — 24.12.2026

- Актуализированы условия распространения исторического APK, карта лицензий, инструкция тестирования и ссылка на ветку драйвера. Не новый выпуск. Код, теги, бинарники и видимость не изменены.

## VolgaWin — 22.12.2026

- Направление VolgaVK Pixel выделено в ветку `volgawin` общего приватного репозитория. Цель: Winlator с интегрированным VolgaVK для совместимых Mali, не только Pixel.
- Это организационное изменение, не новая сборка. Сохранены оригинальные исходники, APK, Lite, SHA-256 и теги `pixel-v0.1`, `pixel-start-072A`. Драйвер развивается в `main`; старые записи ниже относятся к исторической базе.

## Pixel 0.1 (драйвер 0.7.2A) — 22.12.2026

- Winlator Mali Bionic 1.2.1: отключена сторонняя загрузка через Adrenotools, новый нативный компонент и заглушка; Wrapper-v2 загружает встроенный ICD напрямую, обычный Wrapper сохраняет System.
- Отдельный пакет com.volgavk.testx; один APK, Lite-дельта для исходного Standard, архив изменённой нативной части и сборочных скриптов.
- Диагностика локально через ADB. Подпись APK v2, SHA-256, 112 JNI-экспортов, встроенный драйвер и структура Lite проверены; на момент публикации устройство не тестировалось; позднее достигнут рабочий стол Pixel 8 и запуск BAT на POCO X6 Pro, но не Portal.
- Ограничение страниц 4 КБ у ICD/Wrapper, 16 КБ не подтверждены. Это новая интеграция, не улучшение рендера или FPS драйвера. [Исходники и результаты проверки](integrations/pixel/0.1/).

## Pixel Start (драйвер 0.7.2A) — 22.12.2026

- Комплект Windows/ADB для установки оригинального Winlator Mali Bionic 1.2.1 и импорта драйвера, с проверкой SHA-256 и локальным отчётом.
- Исторический диагностический комплект: совместимость Android 17 не подтверждена; Winlator Mali падал до запуска игры. [Исходные скрипты](integrations/pixel/start-072A/).

## 0.7.2A EXP / Probe 1.0.1

- Project renamed from AetherVK to VolgaVK; diagnostic labels and profile variable renamed with backward compatibility.
- Enables `implicit_others_inv` as a cache coherency diagnostic. No verified Portal fix, Vulkan conformance or FPS gain.
- Probe 1.0.1 embeds exactly the 0.7.2A packaged binary, supports both stock and custom modes, and exports reports without ADB.
- Includes perspective, blend/depth/discard, texture copying, BC formats, D24S8/D32S8, MSAA, cubemap, render-to-texture, dynamic geometry and two adapted Khronos CTS cases. Software Vulkan tests reported by Astra; the native 072A offscreen report used Probe 1.0.0; exact Probe 1.0.1 and game Present unverified.

**На русском:** переименование, диагностическая инвалидация кэшей, Probe без ADB. Архивы проверены, встроенная библиотека совпала с драйвером. Оффскрин 072A прошёл на POCO X6 Pro в Probe 1.0.0; точный APK 1.0.1 и игровой Present не подтверждены.

## Prior versions / Ранние версии

[Полная история обновлений Астры](https://github.com/Blohan-Project/VolgaVK/blob/astra-0.6-updates/CHANGELOG.md) • [Archive](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates/astra)


