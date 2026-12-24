# VolgaVK Pixel 0.1 • Experimental / Эксперимент

**22.12.2026.** Отдельная модификация Winlator Mali Bionic 1.2.1 для проверки VolgaVK в играх на Pixel, прежде всего Pixel 8 / Android 17. Версия Vulkan-драйвера остаётся **0.7.2A**; это новая интеграция, а не новый драйвер.

> **Архивная сборка / historical package.** Публичное распространение не согласовано: не подтверждена полнота соответствующих исходников и лицензирования всех компонентов APK. Ссылка на старый релиз предназначена для авторизованного внутреннего архива, не для публичной альфы. [Карта лицензий](../../../LICENSES.md).

## Изменения Астры

- Нативный компонент `libwinlator.so` собран без Adrenotools; настройки опрашивают штатный Vulkan. В игровых Wrapper вместо настоящего Adrenotools установлена заглушка; импорт сторонних драйверов отключён.
- `Wrapper-v2 (VolgaVK 072A)` использует прямую загрузку встроенного ICD через `libvolgapixel.so`. `Wrapper` сохраняет штатный Vulkan.
- Отдельный пакет `com.volgavk.testx` не заменяет старые приложения. Lite восстанавливает подписанный APK из точной исходной версии Standard 1.2.1.
- Windows/ADB-скрипт собирает локальный диагностический отчёт с данными о размере страницы памяти, Vulkan, Wine/FEX и завершении приложения.

## Скачать

[Pixel 0.1 prerelease](https://github.com/Blohan-Project/VolgaVK/releases/tag/pixel-v0.1) — исходные APK (454 068 132 байта), Lite ZIP и Build ZIP. Для лёгкой установки нужны ADB и оригинальный Standard 1.2.1 с ожидаемым SHA-256; иначе используйте полный APK. Подробная оригинальная инструкция: [Lite README](original/lite/README.txt).

## Проверено и ограничения

- CRC всех четырёх новых архивов/APK, SHA-256, криптографическая подпись APK v2 и дайджест подписанных данных проверены. Встроенный ARM64 ICD идентичен ранее выпущенному VolgaVK 0.7.2A; проверены 112 JNI-экспортов упакованной и неурезанной библиотеки.
- Lite воспроизводит побайтовый APK при использовании совпадающих неизменённых записей из полного APK. Оригинальный Standard отдельно не скачивался, Windows/ADB-инсталлятор не запускался. 
- Новый `libwinlator.so` и адаптер выровнены на 16 КБ, но сам ICD и Wrapper имеют ELF-выравнивание 4 КБ: поддержка страниц 16 КБ **не подтверждена**. Целевой первый тест — Pixel 8 с 4096-байтовыми страницами.
- SIGILL предыдущих Winlator подозрительно связан с Adrenotools/linker на Android 17, но устранение сбоя этой сборкой пока не доказано. Реальный запуск, DXVK Present, FPS и другие Pixel ещё не проверены.
- В оригинальном `pack.py` есть ссылка `app/src/main/cpp/zerofg/LICENSE`, тогда как архив содержит `work/cpp/zerofg/LICENSE`. Автономная пересборка не проверена. Исходный код Астры не правился.
- [Отчёт проверки и SHA-256](verification.json). Проверены имена файлов, типовые шаблоны токенов и ключей, вложенные текстовые/конфигурационные файлы; совпадений нет. Это не полный аудит безопасности.

## Source and attribution / Исходники и авторство

[Original build instructions](original/BUILD-PIXEL.md). The exact modified native source and tools are archived under [original/](original/). The Java/Dex, standard Wrapper and other bundled runtime components remain upstream binaries; this is not the complete corresponding source of the full APK. The original Build ZIP retains the unstripped native library for stack symbolication and the driver ZIP, omitted from Git but available in the prerelease. No signing key is included; an independently rebuilt APK requires its own key.

Winlator / BrunoSX (MIT notice), [GunaCharanTeja / WinlatorMali](https://github.com/GunaCharanTeja/WinlatorMali/tree/bionic-mali-1.2.1), Mesa/Panfrost/PanVK and JimVulkan contributors retain their copyrights and component licenses. See original [MIT notice](original/LICENSE), [ZeroFG license](original/work/cpp/zerofg/LICENSE), [PRoot COPYING](original/work/cpp/proot/src/COPYING), and [VolgaVK third-party notices](../../../current/mesa/THIRD_PARTY_NOTICES.md). These are internal experimental archives; review licensing and complete corresponding source/redistribution permissions for all bundled components before public distribution.
