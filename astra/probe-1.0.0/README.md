# AetherVK Probe 1.0.0

Последний диагностический APK до переименования в VolgaVK. Android ARM64/API31+, отчёт без ADB, тесты D24S8/D32S8, MSAA 4x, cubemap, render-to-texture, динамической геометрии, BC1–7 и двух адаптированных тестов Khronos CTS. Проверки на Lavapipe не подтверждают запуск Portal на GPU.

Исходники приложения сохранены без изменений, кроме исключения встроенного бинарника и двух логов. Драйвер AetherVK072A (071B + implicit_others_inv) совпадает побайтно со встроенным бинарником Probe 1.0.0. Точное отдельное дерево драйвера до переименования не подтверждено; архив драйвера прикладывается только как зависимость приложения. Актуальная полная исходная версия после переименования — VolgaVK 0.7.2A в main.

SHA-256:
- AetherVK-Probe-100-source.zip: 4d2c16c4d67bf4dea43b0c88130028e32cc043c62283eb631817a97a15b03c80
- AetherVK-Probe-100.apk: 6cfaea85da0e088aa70522556f193bbea6b4ce6d2f6e50aeeda9555a000ec700
- AetherVK072A.zip: baddc77452bb5025081f92457aa8a5b32f7bfbdb6bd4a86fce8210abeb22ae6c
- libvulkan_panfrost.so: 645c9c8e240719742d9343b6ba4eb0c79e8decde530e709d1ba29b21641c5788
