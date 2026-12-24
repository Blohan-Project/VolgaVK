# VolgaVK 0.7.2A и VolgaVK Probe 1.0.1

Экспериментальная сборка для Android 12+ ARM64 на основе JimVulkan/mali-panvk и Mesa. Для Winlator импортируйте VolgaVK072A.zip целиком и перезапустите контейнер. Для проверки без Winlator установите Probe и выберите «Оба». В режиме диагностики включён implicit_others_inv. Код отрисовки по сравнению с 072A до переименования не менялся.

## Сборка

Для драйвера используйте Linux, Android NDK r27c и зависимости из mesa/compile.sh. Из корня выполните bash mesa/compile.sh /полный/путь/android-ndk-r27c. Архив появится в mesa/dist. Дерево предназначено для сборки с нуля, промежуточные файлы Meson исключены.
Для Probe см. probe/README.txt. Библиотека исключена из Git; создайте probe/lib/arm64-v8a и скопируйте туда libvulkan_panfrost.so из соответствующего проверенного ZIP 072A или собственной сборки. Закрытый ключ не включён.

Профили VOLGAVK_PROFILE — base, diag, noafbc. Старая переменная AETHERVK_PROFILE поддерживается для совместимости. Теги журнала VolgaVK и VolgaVKProbe. Нативный 072A PASS на POCO X6 Pro относится к Probe 1.0.0. Точный APK Probe 1.0.1 после переименования и игровой Present не подтверждены.

[Подробная инструкция / Build guide](../BUILD.md) · [Testing](../TESTING.md).
