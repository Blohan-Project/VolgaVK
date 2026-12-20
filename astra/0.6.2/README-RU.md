# AetherVK 0.6.2 для Winlator Vortek

Для телефона предназначен отдельный AetherVK062.zip. Этот архив содержит исходные изменения и проверки для разработчика.

## Импорт в установленный Winlator

Сохранить AetherVK062.zip в Download во внутренней памяти, без распаковки. В Vortek открыть импорт Adrenotools Driver. В боковом меню системного выбора файлов перейти на сам накопитель телефона, затем в Download. В разделе «Загрузки» Android может выдать URI, который Winlator 11.3 пропустит. Выбрать файл, проверить AetherVK062 в списке, сохранить и полностью перезапустить контейнер.

Загрузка драйвера проверяется в logcat командой `adb logcat -s AetherVK:I`. Строка «0.6.2 vkCreateDevice OK» подтверждает создание устройства внутри драйвера. Сверить PID с процессом запуска. Она не подтверждает вывод кадра. При ошибке импорта памяти AHB журнал содержит VkResult и параметры буфера.

## Сборка драйвера

База JimVulkan/mali-panvk f43437501d8cd8c0733327adaf87d818d86ce64b. Применять к чистым исходникам. Патч включает изменения 0.5-clean и 0.6. Вариант Android без X11, NDK r29, API 31. Среда Linux x86_64, зависимости из README базового проекта, дополнительно readelf. Из каталога с этим README выполнить

```sh
set -e
D="$PWD"
git clone https://github.com/JimVulkan/mali-panvk.git mesa-vortek
cd mesa-vortek
git checkout --detach f43437501d8cd8c0733327adaf87d818d86ce64b
git apply --check "$D/AetherVK-0.6.2.patch"
git apply "$D/AetherVK-0.6.2.patch"
bash build.sh "$ANDROID_NDK_HOME"
python3 "$D/package.py" build-android/libvulkan_panfrost.so "$D/AetherVK062.zip"
```

Штатный build.sh также создаёт пакет в dist. Для AetherVK062 использовать результат package.py.

## Импортёр Winlator

Winlator-11.3-SAF.patch применяется отдельно командой git apply в brunodev85/winlator-app на dce5d3f6486ad36981ec0d74e780f99e5a0a4530. Меняет только импорт Adrenotools через системный выбор файлов. Файл читается из ContentResolver. Для ZIP требуется плоская структура с одним JSON, не более 128 файлов и 256 МиБ после распаковки. Другие типы компонентов сохраняют старый путь. Сам ZIP не изменяет установленный Winlator.

CheckImport.java запускается на JVM с Android org.json и классом DriverImport из патча. Передать путь к исходной .so, затем дважды путь к ZIP. Проверяются установка, переустановка и отказ при пяти ошибках с сохранением установленной библиотеки. Сценарий проверяет входной поток. Интерфейс выбора файла и работу на телефоне он не эмулирует.

Выполнены инкрементальная сборка драйвера, проверка обоих патчей, Android-компиляция класса DriverImport, локальные проверки ZIP и 8 проверок выбора флага Gralloc. Полный APK Winlator не собирался. Проверка на MT6897 и запуск ETS не выполнялись.
