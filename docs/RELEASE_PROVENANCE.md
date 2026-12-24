# Release provenance / Соответствие исходников и релизов
24.12.2026 · [machine-readable manifest](../manifests/release-provenance.json)

All 37 uploaded original assets matched the SHA-256 and byte size recorded by GitHub. The [offline verifier](../tools/verify_release_assets.py) checks local copies and outer ZIP/APK CRC if requested. The following source archives were compared file-by-file using Git blob SHA, not by filename alone. Excluded items are binary/signature artifacts or test logs, not missing source. Exact currently archived source does not prove the published binary was independently rebuilt.

| Original source package | Reference | Matched files | Excluded non-source |
|---|---|---:|---:|
| AetherVK-0.1-source.zip | [v0.1](https://github.com/Blohan-Project/VolgaVK/tree/v0.1) | 1763/1763 | 0 |
| AetherVK-0.3-source.zip | [v0.3](https://github.com/Blohan-Project/VolgaVK/tree/v0.3) | 1773/1773 | 0 |
| AetherVK-0.4-source.zip | [v0.4](https://github.com/Blohan-Project/VolgaVK/tree/v0.4) | 1776/1776 | 0 |
| AetherVK-Stand-0.4.1-source.zip | [stand-v0.4.1](https://github.com/Blohan-Project/VolgaVK/tree/stand-v0.4.1/astra/stand-0.4.1/original) | 1791/1793 | 2 |
| AetherVK-Stand-0.4.2-source.zip | [stand-v0.4.2](https://github.com/Blohan-Project/VolgaVK/tree/stand-v0.4.2/astra/stand-0.4.2/original) | 1793/1796 | 3 |
| AetherVK062-source.zip | [v0.6.2](https://github.com/Blohan-Project/VolgaVK/tree/v0.6.2/astra/0.6.2) | 5/5 | 0 |
| AetherVK-Test-0.6.3-source.zip | [test-v0.6.3](https://github.com/Blohan-Project/VolgaVK/tree/test-v0.6.3/astra/0.6.3) | 22/23 | 1 |
| AetherVK064-source.zip | [v0.6.4](https://github.com/Blohan-Project/VolgaVK/tree/v0.6.4/astra/0.6.4/original) | 4/4 | 0 |
| AetherVK065-source.zip | [v0.6.5](https://github.com/Blohan-Project/VolgaVK/tree/v0.6.5/astra/0.6.5/original) | 5/5 | 0 |
| AetherVK066-source.zip | [v0.6.6](https://github.com/Blohan-Project/VolgaVK/tree/v0.6.6/astra/0.6.6/original) | 10/10 | 0 |
| AetherVK067-source.zip | [v0.6.7](https://github.com/Blohan-Project/VolgaVK/tree/v0.6.7/astra/0.6.7/original) | 10/10 | 0 |
| AetherVK070-EXP-source.zip | [v0.7.0-exp](https://github.com/Blohan-Project/VolgaVK/tree/v0.7.0-exp/astra/0.7.0-exp/original) | 8/9 | 1 |
| AetherVK071-Source.zip | [astra-0.6-updates](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates/astra/0.7.1-exp/original) | 1777/1778 | 1 |
| AetherVK-Probe-090-source.zip | [probe-v0.9.0](https://github.com/Blohan-Project/VolgaVK/tree/probe-v0.9.0/astra/probe-0.9.0/original) | 18/19 | 1 |
| AetherVK-Probe-100-source.zip | [probe-v1.0.0](https://github.com/Blohan-Project/VolgaVK/tree/probe-v1.0.0/astra/probe-1.0.0/original) | 26/29 | 3 |
| VolgaVK-source.zip | [015f918fc65501eccca43f2dab8e493f7f880af9](https://github.com/Blohan-Project/VolgaVK/tree/015f918fc65501eccca43f2dab8e493f7f880af9/current) | 2495/2498 | 3 |

For AetherVK 0.5-clean, the original build kit scripts and hashes are now retained at [build-kit](https://github.com/Blohan-Project/VolgaVK/tree/4f6f01270f24c9e0beeca044b140d1161d37dc5b/archived-patches/0.5-clean-preview/build-kit); all 1,747 files in its bundled base tar matched anchored JimVulkan f434375. Termux .deb binaries are not duplicated in Git.

## Remaining provenance gaps / Что ещё не подтверждено

- AetherVK06V.zip (archived 0.6.1) and Test-0.6 APK share identical ICD SHA-256 `f0d56beef4e4d66160a4d2a56c539942403d49a264b9ae5d171a7f937e0c14a0`. The MT6897/X11 build differs. Original exchange describes a rebuild without X11, but no exact corresponding source/build record for 0.6.1 or initial Test-0.6 app was recovered. Do not present neighboring patch as an exact build.
- Probe 1.0.0 app sources match the preserved source archive; prebranding 072A driver's exact source snapshot was not independently recovered. Probe 1.0.1 and renamed 0.7.2A have matching current source archive. Embedded ICD hashes distinguish them.
- Source patches for 0.6.2–0.6.7 and EXP 0.7.0 are preserved; original source archives match. An anchored patch is not a guarantee of a byte-identical independent rebuild.
- Full VolgaWin Pixel 0.1 runtime is not supported by complete corresponding source or confirmed redistribution permissions. See [VOLGAWIN_COMPONENTS](VOLGAWIN_COMPONENTS.md).

All ordinary driver ZIPs include NOTICE.txt, and standalone and nested Probe/Test APKs include assets/NOTICE.txt (only wrapper ZIPs may lack duplicates). Probe 1.0.x also includes Apache-2.0 text. Do not repackage historical signed files just to duplicate outer notices. D3D11 smoke source and other project-owned portions now have scoped MIT at repository HEAD; preserve upstream notices and accompany any future release with the appropriate license. No new version, tag change or APK modification.
