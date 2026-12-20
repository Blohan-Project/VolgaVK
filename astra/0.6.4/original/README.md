# AetherVK 0.6.4 · MT6897 / Vortek

Патч целиком для чистой базы JimVulkan. Версия 0.6.2 уже включена.
Для сборки нужны зависимости базового проекта, Linux x86_64, NDK r29, Python 3 и readelf. Укажите ANDROID_NDK_HOME.

```sh
D="$PWD"
git clone https://github.com/JimVulkan/mali-panvk.git mesa-vortek
cd mesa-vortek
git checkout --detach f43437501d8cd8c0733327adaf87d818d86ce64b
git apply --check "$D/AetherVK-0.6.4.patch"
git apply "$D/AetherVK-0.6.4.patch"
python3 "$D/test.py" src/panfrost/lib/kmod/kbase_kmod.c
bash build.sh "$ANDROID_NDK_HOME"
python3 "$D/package.py" build-android/libvulkan_panfrost.so "$D/AetherVK064.zip"
```

В kbase добавлена проверка событий poll, сохранение состояния при сбое dup и пропуск ks_set при count=0. В CSF ошибки импорта, сигнала и ожидания переводят очередь в состояние потери устройства. После успешного ожидания всех зависимостей на CPU снимается повторное ожидание уже завершённой части на GPU.

Бинарник собран инкрементально. Проверены патч, ELF, ZIP и обработка событий на Linux. Импорт проверен локально через DriverImport из отдельного патча Winlator. На телефоне не проверено. В hl2_d3d9.log нет ошибок fence. Исправление шума и изменение FPS не подтверждены.
