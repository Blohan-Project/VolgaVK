# VolgaVK Pixel Start — 0.7.2A (22.12.2026)

Архив первого комплекта для диагностики Winlator Mali Bionic 1.2.1 на Pixel через ADB. Скрипт Астры сохранён без изменений: при необходимости скачивает оригинальный Standard APK после подтверждения, сверяет SHA-256, кладёт ZIP драйвера на телефон и локально собирает отчёт. Удаления старых приложений нет. Поддержку Android 17 этот комплект не исправляет.

**Исторический выпуск, не рекомендация к повторному тесту:** позднее получены два падения Winlator Mali с SIGILL в libdl.so + 0x1058 до запуска игры. Для Pixel 8 затем подготовлен отдельный VolgaVK Pixel 0.1. Причина SIGILL пока гипотеза.

- [Оригинальный архив и инструкция](https://github.com/Blohan-Project/VolgaVK/releases/tag/pixel-start-072A)
- [Драйвер 0.7.2A](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.7.2A)
- [Исходная база Winlator Mali](https://github.com/GunaCharanTeja/WinlatorMali/tree/bionic-mali-1.2.1)

SHA-256 оригинального ZIP: `88d60eacce30a7211c640b9d967e831c6f96df375514c30bd871c77aa36fe9b5`. Вложенный ZIP драйвера полностью совпадает с VolgaVK072A.zip. В Git только точные оригинальные скрипт и инструкция; бинарный ZIP в Release. Личные журналы не сохранены.
