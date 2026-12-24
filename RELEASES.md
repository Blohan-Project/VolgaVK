# Release index / Релизы

All historical release tags are preserved. All current releases are experimental prereleases. This list recommends the driver/Probe pair, not the entire historical binary collection. / Все релизы экспериментальные, исторические теги не меняются.

| Recommended test | Download | SHA-256 |
|---|---|---|
| VolgaVK 0.7.2A (Android ARM64 driver) | [VolgaVK072A.zip](https://github.com/Blohan-Project/VolgaVK/releases/tag/v0.7.2A) | `5d951d4a68da0237c4f253eee497d189fbdd98f848a3938e35c2697012ff6844` |
| VolgaVK Probe 1.0.1 (Android 12+, ARM64) | [VolgaVK-Probe-101.apk](https://github.com/Blohan-Project/VolgaVK/releases/tag/probe-v1.0.1) | `e62f52d5977c9154ec9ead52931a48832da111616a8d58dafec91023d8257073` |

Current source at [current/](current/) (source snapshot commit `015f918fc65501eccca43f2dab8e493f7f880af9`). Embedded ARM64 driver identity matches 072A. The report of native 072A PASS on POCO used Probe 1.0.0. Probe 1.0.1 exact device run not independently confirmed. These are not stable or production releases.

Verify hash locally: `sha256sum filename` (Linux), or `Get-FileHash filename -Algorithm SHA256` (PowerShell). A matching hash confirms the file, not device compatibility.

## Historical archives / История

- [Astra 0.6 archive](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates), [historical 0.5-clean-preview](https://github.com/Blohan-Project/VolgaVK/tree/0.5-clean-preview). Early names AetherVK retained.
- [VolgaWin integration branch](https://github.com/Blohan-Project/VolgaVK/tree/volgawin), original Pixel Start and Pixel 0.1 archive tags. Redistribution/source completeness for these bundles is unresolved; these are **not recommended public downloads**. See [LICENSES](LICENSES.md).
- [All existing prereleases](https://github.com/Blohan-Project/VolgaVK/releases); [CHANGELOG](CHANGELOG.md).

Do not retag old files. Never turn a documentation update into a new driver release. New release metadata must specify source commit, actual build, SHA-256, device evidence and limitations; preserve original upstream attribution.

## Archived source and hash verification / Исходники и проверка архивов

[Source/asset provenance](docs/RELEASE_PROVENANCE.md) · [machine-readable manifest](manifests/release-provenance.json) · [offline verifier](tools/verify_release_assets.py).

`python3 tools/verify_release_assets.py /path/to/downloads --all --crc` checks all original assets together; omit `--all` if you have only the selected package. This does not certify rendering or redistribution permission. Historical VolgaWin runtime and unresolved older source provenance are tracked in [Publication gate](docs/PUBLICATION_GATE.md). No release status or visibility has changed.
