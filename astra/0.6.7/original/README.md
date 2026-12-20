# AetherVK067 • диагностика Portal на MT6897

Импортируйте AetherVK067.zip целиком в Vortek, выберите AetherVK067, сохраните контейнер и полностью перезапустите Winlator. Оставьте DXVK 1.10.3, разрешение и параметры игры прежними. Снимите фон меню за 10 секунд и поворот от таймера к стеклу. Если меню не открылось, запишите этап остановки. Вернуться можно выбором прежнего драйвера и перезапуском контейнера.

Для проверки запуска по возможности выполните после теста на подключённом ПК

    adb logcat -d -v threadtime -s AetherVK:I

Ищите в процессе игры строку «0.6.7 vkCreateDevice OK sync=1 no_crc=1 noafbc=1 linear=1». Она подтверждает создание устройства и флаги. Фактическая раскладка зависит от типа изображения. Версия в HUD Vortek для проверки сборки недостаточна.

Диагностика включает ожидание CSF после отправки команд, отключает CRC для пропуска записи тайлов, запрещает AFBC и принуждает выбор линейной раскладки в panvk_image_can_use_mod. Последние два режима пересекаются. Возможны просадки FPS, увеличение расхода памяти и несовместимость отдельных изображений. Изменение результата не изолирует причину. Замер скорости в этом режиме не показателен.

## Сборка

Установите зависимости сборки JimVulkan, NDK r29 и задайте ANDROID_NDK_HOME. Из каталога комплекта выполните

    D="$PWD"
    git clone https://github.com/JimVulkan/mali-panvk.git mesa067
    cd mesa067
    git checkout --detach f43437501d8cd8c0733327adaf87d818d86ce64b
    git apply --check "$D/AetherVK-0.6.7.patch"
    git apply "$D/AetherVK-0.6.7.patch"
    bash build.sh "$ANDROID_NDK_HOME"
    python3 "$D/package.py" build-android/libvulkan_panfrost.so "$D/AetherVK067.zip"

Если уже применён патч 0.6.6, примените только 0.6.6-to-0.6.7.patch. Комплект содержит полную разницу с базой и отдельную разницу версий. Дерево Mesa скачивается отдельно.

## Проверки из каталога Mesa

    python3 "$D/test.py" src/panfrost/lib/kmod/kbase_kmod.c
    python3 "$D/test_copy.py" src/panfrost/vulkan/panvk_host_copy.c
    python3 "$D/test_bc.py" src/compiler/glsl/bc_decoder.glsl
    bash "$D/validate.sh" "$D/spv"

Поставка собрана инкрементально с NDK r29. Проверены обе схемы применения патчей, маска 0x80038 в машинном коде, 18 модулей SPIR-V в библиотеке, зависимости и экспорт ELF, тесты CPU и локальный Java-тест DriverImport. Проверки на телефоне не было.
