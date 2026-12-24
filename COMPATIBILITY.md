# Compatibility / Совместимость

Experimental testing only. A result is specific to the exact package, device, OS, emulator and workload; an older green Probe result is not validation of the latest release.

| Device / GPU | Environment / Среда | Verified / Подтверждено | Current 0.7.2A |
|---|---|---|---|
| Pixel 8 / Mali-G715 MC7 | Android 17, native Probe | 0.7.1/Probe 0.9.0: all 11 comparisons within tolerance, BC1–7 passed | Not yet verified on Mali / Не проверено |
| POCO X6 Pro / MT6897 / Mali-G615 MC6 | Android version reported as 17 in Probe 1.0.0 | 22 Dec 2026: driver identifies as PanVK-G615 MC6 072A; 11 frame comparisons, 0/720896 pixels outside tolerance (max channel difference 1); D24S8, D32S8, MSAA 4x, cubemap, dynamic geometry and BC1–7 pass; 0 custom failures/skips | 072A native offscreen PASS; exact renamed Probe 1.0.1 APK and Vulkan Present not verified / Оффскрин пройден; Present и APK 1.0.1 не подтверждены |
| POCO X6 Pro / MT6897 / Mali-G615 MC6 | Winlator Vortek, DXVK 1.10.3 | Portal started with earlier experimental builds; intermittent stretched triangles and noise, build identity not established in later video | Fix unconfirmed / Исправление не подтверждено |
| TECNO POVA 7 Ultra 5G / Mali-G615 family | Android | Device/profile candidate | Not tested / Нет теста |
| POCO X7 Pro | Android | Candidate | Not tested / Нет теста |

### VolgaWin (Pixel 0.1) / Отдельный Winlator для Mali

| Environment / Среда | Status / Статус |
|---|---|
| Pixel 8 / Android 17 | Pixel 0.1 reached Windows-like desktop on 22 Dec; scrcpy keyboard/mouse issues persist with UHID enabled and relative mouse toggle tried. Gameplay and actual VolgaVK rendering unverified / Рабочий стол запустился, ввод проблемный; игра и DXVK не подтверждены |
| POCO X6 Pro / VolgaWin Pixel 0.1 | BAT launched, Portal did not launch; other EXEs not tested / BAT запускается, Portal нет; другие EXE не проверялись |
| Other Mali-based Pixels | Untested / Не проверено |
| 16 KiB pages | Driver and Wrapper have 4 KiB ELF alignment; not validated / Поддержка не подтверждена |
| Actual games / DXVK / Present | No successful game or Present confirmed for Pixel 0.1 / Успешный запуск игры и Present не подтверждены |

[Pixel 0.1 integration details](integrations/pixel/0.1/). Historical VolgaWin bundles have unresolved redistribution/source review; do not treat them as recommended public-alpha downloads.

**Probe 1.0.0:** the overall PARTIAL was the stock driver skipping nine unsupported BC tests; the custom driver passed all its graphics tests. Surface CPU post (90/90) is not Vulkan Present. The native 072A result does not establish performance or correctness in Wine/DXVK or a fix for Portal. / PARTIAL относится к девяти неподдерживаемым BC-тестам штатного драйвера; у 072A нет ошибок или пропусков. Вывод через CPU не доказывает Vulkan Present.

### Known issues / Известные проблемы

- Portal: intermittent missing/corrupted geometry and noise, including near the radio in the first room/menu background; root cause unknown. / Артефакты геометрии и шум, причина не установлена.
- Winlator: rendering and swapchain support depend on the specific Vortek build. System Vulkan may not present in the reported Winlator setup. / Вывод изображения зависит от Vortek; штатный Vulkan в данной конфигурации не отрисовывал.
- Native Probe is not DXVK, Wine, Vortek or Vulkan Present. Serialized fence waits do not rule out in-flight synchronization faults. / Probe не проверяет те же пути, что игры, и не исключает рассинхронизацию нескольких кадров.
- 0.7.2A cache invalidation is experimental, not a verified performance improvement. / Влияние на FPS и стабильность требует тестов.
- DX11 games, Switch emulators and broader Mali devices: unverified. / DX11, Switch и другие GPU пока не проверены.

### Report / Отчёт

Attach exact driver package/version, device and OS, Winlator and DXVK versions, game and reproduction steps, screenshot/log (remove private data) or exported Probe report. Report expected versus actual result.


## Test coverage gaps / Что ещё нужно проверить

Independent reports on different SoCs, Android versions/page sizes, simultaneous in-flight frames, actual Winlator/Vortek + DXVK Present, texture/geometry artifacts in Portal, and comparable repeatable workloads are particularly valuable. Do not infer support for all Mali GPUs from a single G615 result. [Testing instructions](TESTING.md) and [Issue templates](https://github.com/Blohan-Project/VolgaVK/issues/new/choose).
