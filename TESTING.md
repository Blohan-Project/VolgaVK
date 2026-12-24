# Testing and reports / Тестирование и отчёты

**Do not modify the system driver.** No root required for Probe. Back up emulator settings before changing custom drivers. Stop testing on device instability, repeated crashes or overheating.

## 1. Native Probe / Нативный тест

- Download the exact [Probe 1.0.1 APK](https://github.com/Blohan-Project/VolgaVK/releases/tag/probe-v1.0.1); check SHA-256 in [RELEASES](RELEASES.md). Install separately on Android 12+ ARM64.
- Open Probe. First run starts **Both / Оба** (stock, then bundled 072A). Leave it open until **END** and group results. Save TXT or use Share.
- If it crashes, reopen and export the previous report **before any new run**; a new test replaces the log.
- `FAIL`: a Vulkan call/data check failed. `CHECK`: pixels outside tolerance. `PARTIAL`: skipped or unmatched tests. Stock lacking BC support can cause skips; identify which backend had the issue.
- Preview is CPU-posted; the test renders offscreen. A good Probe result is not a D3D/Winlator/WSI/Present result.
- Optional ADB if already available: `adb logcat -d -s VolgaVKProbe VolgaVK` (check captured output for personal information before sharing). No ADB is required for a normal report.

Скачайте APK, проверьте хэш, установите отдельно. Запустите «Оба» и дождитесь END. Нажмите сохранить TXT / поделиться. После вылета заново откройте приложение и отправьте предыдущий отчёт до следующего запуска. При FAIL/CHECK/PARTIAL укажите конкретный тест и драйвер. Нативный оффскрин ≠ Vulkan Present.

## 2. Winlator / Vortek

If your existing compatible Winlator build supports loading custom Mali drivers, import the complete [VolgaVK072A.zip](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.7.2A) from the emulator driver menu. Select the correct driver, restart the same container. Do not assume Turnip is an applicable baseline for a Mali GPU. System Vulkan may not render in a specific Winlator configuration; report that as a separate result.

Test one game at a time with the same resolution, API/DXVK version, graphics settings, container and workload. Record game/executable name and exact install/binary version, emulator backend, driver identifier in logs/HUD if available, observed stage (desktop, game launch, menu, rendered frames, resize, exit), crashes, visual artifacts and timing. Don't report FPS as improved without comparable repeat measurements. If a game crashes, retain the failed-run log before retry.

В совместимом Winlator Vortek импортируйте ZIP целиком; не прошивайте драйвер. Перезапустите контейнер, выберите прежнюю игру и настройки. Сначала проверьте какой драйвер реально загрузился. Зафиксируйте DXVK, API, разрешение, точку сбоя, скрин и лог. Если сток не выводит изображение, так и укажите, не подменяйте сравнение данными другого GPU. Не требуется ставить VolgaWin, чтобы отправить нативный отчёт.

## 3. What to send / Что отправить

Open [Issues](https://github.com/Blohan-Project/VolgaVK/issues/new/choose) and select the appropriate template. Include:
- Phone model, SoC/GPU, Android version; page size if known; package/version/hash.
- Probe mode/end status, or game/emulator/DXVK/API settings; repeatable steps and expected vs actual behavior.
- Exported Probe TXT, relevant filtered log and optional screenshot/video. Even a failure or skip is useful.
- Redact device serial, account identifiers, IMEI, private paths, phone/email, credentials, game license keys and any unrelated messages. Share only the relevant lines; don't share unfiltered system-wide logs or proprietary game files.

Модель, GPU/SoC, Android, размер страницы если известен, точная версия. Для игры — Winlator/Vortek/DXVK, API, настройки и шаги. Прикрепляйте TXT/лог и при необходимости скрин. Скройте личные данные, ключи и токены. Не выкладывайте игры или конфиденциальные журналы.

Security findings: do not open a public issue with a secret. See [SECURITY](SECURITY.md).
