# Probe 0.9.0

Диагностическое приложение Астры. Встроен тот же AetherVK 0.7.1 EXP, без обновления драйвера. Добавлены попиксельное сравнение 11 тестовых кадров со штатным Vulkan, перспектива и индексированная геометрия, кадры до 48 вызовов отрисовки с прозрачностью, глубиной и discard, а также копирование квадрантов RGBA8 + depth и BC1/2/3.

На Pixel 8 AetherVK прошёл все проверки без ошибок и пропусков; во всех 11 сравнениях нет пикселей вне допуска. Синхронизация проверяется с ожиданием fence после каждого submit, вывод сделан через CPU. Это не тест перекрывающихся кадров или Vulkan Present в Winlator. Исправление Portal не подтверждено.

Исходники Probe сохранены без правок, без тестовых логов, ключей и вложенной сборки. Архивы прошли проверку целостности; ARM64 probe проверен через ELF, APK внутри Windows ZIP совпал с отдельным APK, SHA-256 встроенного драйвера совпал с 0.7.1 EXP. Пересборка здесь не выполнялась.

[AetherVK-Probe-090-source.zip](https://chatgpt.com/library?file_id=libfile_fde3_f-8588ef99342881919508faa5a93e194c_99f67d6c0f4081919123e26715bb0dea&account_id=personal) · [AetherVK-Probe-090.apk](https://chatgpt.com/library?file_id=libfile_fde3_f-09ab29d2e1648191b59861a91514bd25_99f67d6c0f4081919123e26715bb0dea&account_id=personal) · [AetherVK-Probe-090-Windows.zip](https://chatgpt.com/library?file_id=libfile_fde3_f-c5ecca65f25c8191890d92561d5a55d1_99f67d6c0f4081919123e26715bb0dea&account_id=personal) · [SHA-256](SHA256SUMS.txt)
