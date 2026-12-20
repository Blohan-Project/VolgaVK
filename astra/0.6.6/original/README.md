# AetherVK 0.6.6 для Vortek, MT6897

В Winlator импортируйте AetherVK066.zip целиком, выберите AetherVK066, сохраните контейнер и перезапустите его. Версия 0.6.5 может оставаться установленной. Для сравнения оставьте DXVK 1.10.3 и остальные настройки прежними. В Portal проверьте меню, поворот от таймера вправо, стекло и комнату с кубом. HUD PanVK не различает версии сборки. Для проверки загруженного драйвера в logcat ищите «0.6.6 vkCreateDevice OK» с тегом AetherVK и PID игры.

## Изменения

- PanVK использует раздельные compute pipelines и ключи кэша для BC4_SNORM и BC5_SNORM. Форматы вывода R8_SNORM и R8G8_SNORM согласованы со скрытой плоскостью. В этих двух вариантах убрана запись статистики. Выбор нативных форматов не менялся.
- Декодеры с источником-изображением объявляют 32 байта push constants. Раньше SPIR-V объявлял 48 при диапазоне 32, что воспроизводилось как VUID-VkComputePipelineCreateInfo-layout-10069. Дополнительные поля сохранены для BC_SRC_BUFFER.
- VK_EXT_host_image_copy использует раскладку каждой стороны и array_stride_B для массива, 64-битную базу синхронизации и одно освобождение общей карты плоскостей. Это отдельный путь от vkCmdCopyBufferToImage в DXVK 1.10.3.
- Сохранены изменения 0.6.5, включая повышенный расход памяти при декодировании BC1–3 в RGBA8. Причина шума Portal не установлена. Проверки на Mali и замеров FPS нет.

## Сборка из чистой базы

Нужны зависимости JimVulkan, Linux x86_64, NDK r29, Python 3 и readelf. Задайте ANDROID_NDK_HOME. Из каталога этого комплекта выполните

```sh
D="$PWD"
git clone https://github.com/JimVulkan/mali-panvk.git mesa-vortek
cd mesa-vortek
git checkout --detach f43437501d8cd8c0733327adaf87d818d86ce64b
git apply --check "$D/AetherVK-0.6.6.patch"
git apply "$D/AetherVK-0.6.6.patch"
bash build.sh "$ANDROID_NDK_HOME"
python3 "$D/package.py" build-android/libvulkan_panfrost.so "$D/AetherVK066.zip"
```

При наличии исходников 0.6.5 примените только 0.6.5-to-0.6.6.patch. Полный патч уже содержит все изменения.

## Проверки

Из каталога Mesa, с переменной D из инструкции выше. Для теста Vulkan нужен lavapipe с очередью compute в семействе 0, когерентной памятью, поддержкой линейных изображений, Vulkan Loader и слоем валидации. Укажите путь к локальному ICD в VK_ICD_FILENAMES.

```sh
set -e
python3 "$D/test_copy.py" src/panfrost/vulkan/panvk_host_copy.c
python3 "$D/test_bc.py" src/compiler/glsl/bc_decoder.glsl
python3 "$D/test.py" src/panfrost/lib/kmod/kbase_kmod.c
bash "$D/validate.sh" "$D/spv"
cc -Wall -Werror -Iinclude "$D/test_gpu.c" -o "$D/test_gpu" -l:libvulkan.so.1
export VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation
for f in "$D"/spv/bc_decoder_*8sn*.spv; do "$D/test_gpu" "$f"; done > "$D/validation.log" 2>&1
cat "$D/validation.log"
if grep -E 'VUID|Validation Error' "$D/validation.log"; then exit 1; fi
```

Выпуск собран инкрементально с NDK r29. Оба патча проверены на соответствие исходникам. Проверены 18 модулей spirv-val и наличие их байтов в итоговой библиотеке. На llvmpipe LLVM 19 прошли четыре запуска Vulkan без сообщений валидации. Проверяются два слоя или среза, запись 7×5 в 8×8, знаки каналов и сохранение границы. Тест копирования компилирует функции PanVK с тестовыми структурами и линейными изображениями, без ядра Mali. Он прошёл 6/6 против 1/6 до изменений. Также прошли CPU-проверки BC1–3 и шести состояний fence. Импорт проверен локальным Java-тестом DriverImport. Запуск на устройстве этим не проверяется.
