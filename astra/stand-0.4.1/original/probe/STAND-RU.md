# AetherVK Stand 0.4.1
APK для Android 12+ (ARM64). Устанавливается отдельно от AetherVK Test 0.4. Драйвер libvulkan_panfrost.so побайтно совпадает с драйвером из старого APK.

## Проверка на телефоне
1. **Present · штатный Vulkan**: должно появиться 28 вращающихся кубов. Успех означает 240 успешных acquire, submit и present в SurfaceView. Это контроль, не проверка AetherVK.
2. **Present · AetherVK Balanced**: если публичный Android WSI отсутствует у выбранного HAL, увидишь SKIP. Драйвер не подменяется штатным.
3. **3D · AetherVK без экрана**: та же индексная сцена с 28 экземплярами, vertex/index buffer, UBO/дескриптором, барьерами и GPU→CPU readback. На успехе 32 проверенных кадра с разными контрольными суммами. Present 0 в этом режиме нормально. Старые Compute/Render и сравнение четырёх режимов остались внизу.
4. Нажми **Скопировать отчёт**. После вылета сначала скопируй отчёт, не перезапуская тест. **Сохранить Android tombstone** выгружает системный backtrace (.pb), только если Android его сохранил. Иначе приложи вывод adb logcat -d -b crash.

В отчёте начало/конец вызовов, которые делает стенд. При SIGSEGV/SIGABRT сохраняются последние 50 мс и текущий вызов, даже если он начался раньше. Полный backtrace пишет Android debuggerd. VK_EXT_debug_utils добавляет предупреждения там, где доступно.

## Что не доказывает тест
Сцена синтетическая, не Wine, DXVK или игровой RenderDoc replay. Android WSI и вывод X11/Wayland под Winlator различаются. Штатный контроль нельзя считать успешным Present AetherVK. Публичные Surface/Swapchain обычно принадлежат системному загрузчику, а не HAL, см. [AOSP](https://source.android.com/docs/core/graphics/implement-vulkan#window-system-integration). Штатный RenderDoc Android использует системный Vulkan, см. [исходник](https://github.com/baldurk/renderdoc/blob/v1.x/renderdoc/driver/vulkan/vk_android.cpp).

## Сборка
NDK r29, Android SDK platform 35, Build Tools 35 и Java 21. Укажи абсолютные пути ANDROID_NDK_HOME, BT (папка с aapt2/d8/apksigner), API (android.jar), DRIVER (libvulkan_panfrost.so из старого APK), KEYSTORE (свой тестовый ключ), PASS (его пароль в переменной окружения), затем запусти bash probe/build-stand.sh. Приватный ключ в архив не входит.

## Проверено
ARM64, подпись APK v3, 16 KiB ELF alignment, zipalign, совпадение SHA-256 драйвера со старым APK. Linux/lavapipe и Khronos validation: 240/240 кадров headless swapchain, 32/32 offscreen с readback. Тест заменяет только Android-поверхность на headless; это не тест телефона, gralloc или Mali. Тест сигналов проверяет окно 50 мс, незавершённый вызов и передачу SIGSEGV/SIGABRT предыдущему обработчику.
