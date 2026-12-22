# Compatibility / Совместимость

Experimental testing only. A result is specific to the exact package, device, OS, emulator and workload; an older green Probe result is not validation of the latest release.

| Device / GPU | Environment / Среда | Verified / Подтверждено | Current 0.7.2A |
|---|---|---|---|
| Pixel 8 / Mali-G715 MC7 | Android 17, native Probe | 0.7.1/Probe 0.9.0: all 11 comparisons within tolerance, BC1–7 passed | Not yet verified on Mali / Не проверено |
| POCO X6 Pro / MT6897 / Mali-G615 MC6 | Winlator Vortek, DXVK 1.10.3 | Portal started with earlier experimental builds; intermittent stretched triangles and noise, build identity not established in later video | Fix unconfirmed / Исправление не подтверждено |
| TECNO POVA 7 Ultra 5G / Mali-G615 family | Android | Device/profile candidate | Not tested / Нет теста |
| POCO X7 Pro | Android | Candidate | Not tested / Нет теста |

### Pixel 0.1 integration / Отдельный Winlator для Pixel

| Environment / Среда | Status / Статус |
|---|---|
| Pixel 8 / Android 17 | Earlier Winlator 11.3, Bannerlator and Mali Bionic 1.2.1 SIGILL; modified Pixel 0.1 untested / Выход из SIGILL не подтверждён |
| Other Mali-based Pixels | Untested / Не проверено |
| 16 KiB pages | Driver and Wrapper have 4 KiB ELF alignment; not validated / Поддержка не подтверждена |
| Actual games / DXVK / Present | Untested on Pixel 0.1 / Нет проверки |

[Pixel 0.1 integration details and releases](integrations/pixel/0.1/).

### Known issues / Известные проблемы

- Portal: intermittent missing/corrupted geometry and noise, including near the radio in the first room/menu background; root cause unknown. / Артефакты геометрии и шум, причина не установлена.
- Winlator: rendering and swapchain support depend on the specific Vortek build. System Vulkan may not present in the reported Winlator setup. / Вывод изображения зависит от Vortek; штатный Vulkan в данной конфигурации не отрисовывал.
- Native Probe is not DXVK, Wine, Vortek or Vulkan Present. Serialized fence waits do not rule out in-flight synchronization faults. / Probe не проверяет те же пути, что игры, и не исключает рассинхронизацию нескольких кадров.
- 0.7.2A cache invalidation is experimental, not a verified performance improvement. / Влияние на FPS и стабильность требует тестов.
- DX11 games, Switch emulators and broader Mali devices: unverified. / DX11, Switch и другие GPU пока не проверены.

### Report / Отчёт

Attach exact driver package/version, device and OS, Winlator and DXVK versions, game and reproduction steps, screenshot/log (remove private data) or exported Probe report. Report expected versus actual result.

