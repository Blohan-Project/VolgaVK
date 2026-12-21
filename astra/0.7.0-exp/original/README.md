# AetherVK070-EXP • Android ARM64 API 31+
Тестовый ZIP для Vortek. Импортировать целиком, выбрать AetherVK070-EXP, перезапустить Winlator. Не устанавливать в систему. Для отката вернуть системный драйвер и перезапустить.
Сравнить одну сцену Portal на штатном драйвере и EXP при одинаковых настройках. Записать 20 секунд с радио и стеклом, FPS и модель. На ПК после запуска выполнить
    adb logcat -d -v threadtime -s AetherVK:I
Нужны строки 0.7.0 EXP и 0.7.0 vkCreateDevice OK из одного процесса. Первая подтверждает подбор, вторая создание устройства. Рендер проверяется отдельно.
Профили экспериментальные. shiba/husky добавляют noafbc, LJ9/MT6897 добавляют noafbc и no_crc, остальные ничего. Флаги PANVK_DEBUG сохраняются. Если процесс драйвера получает AETHERVK_PROFILE, base отменяет добавки, diag добавляет все четыре флага 067, noafbc добавляет только noafbc. Vortek может не передать переменную. Выбор один раз за процесс. Нет обучения, сетевой отправки или изменений ядра.
## Воспроизведение бинарного эксперимента
Linux x86_64, NDK r29 toolchains/llvm/prebuilt/linux-x86_64/bin в PATH, python3 с unicorn. Выполнить bash build.sh /absolute/path/AetherVK067.zip. Только точная библиотека с SHA256 из package_exp.py. Пакет использует исходный ELF 067 и новый модуль C в конце RX сегмента. Виртуальные адреса старого кода сохранены. Новый код доступен через сегмент, без отдельной секции. test_arm.py исполняет изменённую часть инициализации с имитацией трёх функций Android/libc. Android linker и реальный GPU не тестировались.
## Альтернативная сборка из исходников
https://github.com/JimVulkan/mali-panvk commit f43437501d8cd8c0733327adaf87d818d86ce64b
В каталоге чистой базы последовательно git apply для AetherVK-0.6.7.patch и 067-to-070.patch, затем по инструкции upstream ./build.sh с NDK r29. Метаданные упаковщика upstream заменить на meta.json из EXP. Проверена применимость, полная пересборка не проводилась.
## Ядра
https://android.googlesource.com/kernel/google-modules/gpu/+/refs/heads/android-gs-shusky-6.1-android16/mali_kbase/Kbuild
Для не-GS101 по умолчанию CSF. Это не подтверждает uAPI конкретной прошивки.
https://github.com/isus203/TECNO_Kernel_OpenSource/tree/android15_kernel_MT6897
В просмотренном дереве drivers/gpu нет kbase. Рекурсивный ответ API усечён. Версию модуля надо проверять на устройстве.
