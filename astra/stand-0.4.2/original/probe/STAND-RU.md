# AetherVK Stand 0.4.2
APK для Android 12+ (ARM64). Устанавливается отдельно от AetherVK Test 0.4 и Stand 0.4.1. Драйвер libvulkan_panfrost.so побайтно совпадает с драйвером из старого APK.

## Проверка на телефоне
1. **Present · штатный Vulkan**: должно появиться 28 вращающихся кубов. Успех означает 240 успешных acquire, submit и present в SurfaceView. Это контроль, не проверка AetherVK.
2. **Present · AetherVK Balanced**: если публичный Android WSI отсутствует у выбранного HAL, увидишь SKIP. Драйвер не подменяется штатным.
3. **3D · AetherVK без экрана**: та же индексная сцена с 28 экземплярами, vertex/index buffer, UBO/дескриптором, барьерами и GPU→CPU readback. На успехе 32 проверенных кадра с разными контрольными суммами. Present 0 в этом режиме нормально. Старые Compute/Render и сравнение четырёх режимов остались внизу.
4. Нажми **Скопировать отчёт**. После вылета сначала скопируй отчёт, не перезапуская тест. **Сохранить Android tombstone** выгружает системный backtrace (.pb), только если Android его сохранил. Иначе приложи вывод adb logcat -d -b crash.

В отчёте начало/конец вызовов, которые делает стенд. При SIGSEGV/SIGABRT сохраняются последние 50 мс и текущий вызов, даже если он начался раньше. Полный backtrace пишет Android debuggerd. VK_EXT_debug_utils добавляет предупреждения там, где доступно.

## Новый тест Submit A/B
Нажми «Запустить сравнение». В разделе Compute каждого профиля будет 3 строки SUBMIT A/B. В каждом плече один шейдер запускается на четырёх одинаковых непересекающихся участках памяти; все 262144 результатов проверяются в каждом замере.
- 1 submit / 1 CB: один вызов очереди, один command buffer, четыре dispatch.
- 1 submit / 4 CB: один вызов очереди, четыре command buffer, по одному dispatch.
- 4 submit / 4 CB: четыре вызова очереди, по одному command buffer и dispatch. Между этими вызовами нет CPU-ожидания.
- CPU — время всех QueueSubmit, wait — время QueueWaitIdle после них (не чистое GPU-время), total — сумма обоих этапов по каждому прогону. CPU/total показывают медиану/p90, wait — медиану. Для каждого плеча 3 прогрева, затем 15 замеров. Порядок плеч меняется по кругу.
- Сравнение 1/4 и 4/4 лучше выделяет накладные расходы дополнительных вызовов очереди, а 1/1 и 1/4 — возможную стоимость дробления командных буферов. Замер Pipeline (first in run) не является гарантированно холодным.

Отправь скопированный отчёт сначала в прямом порядке, затем дай телефону остыть и повтори в обратном. Профили CSF, интервалы опроса и reuse не менялись. Это новая версия APK стенда, а не новая версия файла драйвера.

## Что не доказывает тест
Сцена синтетическая, не Wine, DXVK или игровой RenderDoc replay. Android WSI и вывод X11/Wayland под Winlator различаются. Штатный контроль нельзя считать успешным Present AetherVK. Публичные Surface/Swapchain обычно принадлежат системному загрузчику, а не HAL, см. [AOSP](https://source.android.com/docs/core/graphics/implement-vulkan#window-system-integration). Штатный RenderDoc Android использует системный Vulkan, см. [исходник](https://github.com/baldurk/renderdoc/blob/v1.x/renderdoc/driver/vulkan/vk_android.cpp).

## Сборка
NDK r29, Android SDK platform 35, Build Tools 35 и Java 21. Укажи абсолютные пути ANDROID_NDK_HOME, BT (папка с aapt2/d8/apksigner), API (android.jar), DRIVER (libvulkan_panfrost.so из старого APK), KEYSTORE (свой тестовый ключ), PASS (его пароль в переменной окружения), затем запусти bash probe/build-stand.sh. Приватный ключ в архив не входит.

## Проверено
ARM64, подпись APK v3, 16 KiB ELF alignment, zipalign, совпадение SHA-256 драйвера со старым APK. Linux/lavapipe и Khronos validation: 240/240 кадров headless swapchain, 32/32 offscreen с readback. Submit A/B: три плеча по 15 образцов, исходный тест fence 12/12. Тест заменяет только Android-поверхность на headless; это не тест телефона, gralloc или Mali. Тест сигналов проверяет окно 50 мс, незавершённый вызов и передачу SIGSEGV/SIGABRT предыдущему обработчику.
