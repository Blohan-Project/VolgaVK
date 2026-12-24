# AetherVK 0.6 · MT6897

Экспериментальный драйвер ARM64 для POCO X6 Pro 5G (2311DRK48G, Mali-G615 MC6). Не путать с Xiaomi 17T / Mali-G720.

- Включает 0.5-clean; убраны экспериментальные профили ожидания и переиспользования CSF из ранних версий.
- Для MT6897 учтены свойства Gralloc для 64-битного флага NO_AFBC; оставлен 32-битный путь. Есть Android HAL и вариант с XCB, а также отдельная Android-сборка для Vortek без X11.
- Автономный стенд сравнивает Compute, Render и AHardwareBuffer. В тесте телефона compute и базовый рендер прошли; GPU compute 3,278 мс против 1,338 мс у стока. Первоначальная проверка AHB дала ложный FAIL (исправлено в стенде 0.6.3); это не подтверждение работоспособности AHB-рендера. Импорт в Winlator и запуск ETS не подтверждены.

Патч в этой папке применяется к чистому [JimVulkan/mali-panvk f434375](https://github.com/JimVulkan/mali-panvk/commit/f43437501d8cd8c0733327adaf87d818d86ce64b), а не поверх ветки 0.4. Готовые исторические файлы: [драйвер MT6897 и тестовый APK](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.6), [Vortek 0.6.1 (архив)](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.6.1-archive). Точная исходная ревизия бинарника Vortek 0.6.1 не подтверждена.
