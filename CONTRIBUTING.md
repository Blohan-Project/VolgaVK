# Contributing / Как помочь

VolgaVK is an experimental alpha based on Mesa PanVK, aiming at usable Mali rendering, not benchmark-only wins. We welcome device tests, minimal reproductions, patches, review and documentation.

- Start with [TESTING](TESTING.md), [COMPATIBILITY](COMPATIBILITY.md) and [RELEASES](RELEASES.md). Search existing issues; report a single reproducible problem and exact versions.
- Prefer portable minimal fixes, tests and clear before/after evidence. Keep upstream copyrights and SPDX headers. Explain the originating revision, change and limitations.
- Driver/Probe contributions target `main`; VolgaWin integration work targets `volgawin`. Historical branches/tags are archival. Don't rebase or rewrite shared history, repoint old tags or bundle unverified dependencies.
- For code changes: use a separate branch; include build or unit-test logs, actual device results when available, and what you did not test. Differentiate offscreen, CPU preview, WSI Present and real games. Don't edit unrelated code or claim conformance.
- Public alpha priorities: Mali kbase/CSF synchronization, memory/cache coherency, BC format/host-copy regressions, AFBC/gralloc, Android or X11 WSI/Present, DXVK game reproductions, build reproducibility and documentation.
- Do not send personal information, signing keys, tokenized URLs, proprietary binaries/game assets or entire private logs. See [LICENSES](LICENSES.md) and [SECURITY](SECURITY.md).
- New upstream-derived patches retain the applicable upstream license; original project-owned contributions use the scoped MIT LICENSE; imported portions retain their original licenses. Do not apply a blanket license to the repository.

## По-русски

Нужны добровольцы с любыми совместимыми Mali и разработчики. Сначала воспроизводимость: точная версия, тест и шаги, потом минимальный патч. Прикладывайте отчёт до/после, указывайте что не проверено; зелёный Probe не равен запуску игры. Исправления драйвера и тестера отправляются в main, интеграции в volgawin. Архивные ветки и теги сохраняем. Не меняйте чужие лицензии и не добавляйте секреты. Наиболее полезны исправления синхронизации, буферов, текстурных форматов, gralloc/WSI, падений DXVK и расширение тестовой матрицы.
