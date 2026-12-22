AetherVK Probe 1.0.0 • arm64 • Android 12+
При первом открытии запускается «Оба». Сначала системный Vulkan, потом встроенный 072A. Оставить приложение открытым до END. Сохранить TXT или поделиться. При аварии снова открыть, отправить предыдущий отчёт до нового запуска. Для повторной проверки выбрать один драйвер или оба. Новый запуск заменяет журнал.

FAIL — ошибка вызова или данных. CHECK — пиксели отличаются от стока за пределами допуска, нужна проверка. PARTIAL — есть пропуски, например BC на стоке или сравнение без парного кадра. Итоги по группам. Сравнение со стоком выполняется для 10 кадров перспективы и смешивания в режиме «Оба». Остальные тесты используют вычисленный эталон. Кадры 256x256 вне экрана, вывод превью через CPU. Это не тест WSI, DXVK, Vortek или Portal. На Linux вывод на Android Surface пропущен (0/90).

Сборка приложения с готовым бинарником 072A в lib. Linux, JDK 21, Python 3, Android Build Tools 35 в android-15, платформа android-35, NDK android-ndk-r27c включая shader-tools. Задать переменную PASS для своего ключа, выполнить bash build.sh. Ключ не включён. В hostlog и clog приведён прогон Linux Lavapipe. Для host.sh нужны заголовки Vulkan в host, loader, Lavapipe и validation layers в каталогах из export. checkcompute.py формирует Linux-обёртку для вычислительной части без JNI.
Два сценария из KhronosGroup/VK-GL-CTS (Apache-2.0) исполняются собственным кодом, без Amber runner. Исходные файлы в assets, GLSL извлекается при сборке. Это не сертификация.
https://github.com/KhronosGroup/VK-GL-CTS/tree/main/external/vulkancts/data/vulkan/amber/compute
atomic_barrier_sum_small.amber
shared_memory_divergent_writes/read_xor/workgroup_size_64.amber (read_xor64.amber)
