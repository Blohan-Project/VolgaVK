# VolgaWin Pixel 0.1 — bundled components / Состав старого APK
**Audit date: 24 December 2026. Historical integration, redistribution on hold.**

The exact original APK SHA-256 is recorded in [release provenance](../manifests/release-provenance.json). The inspection found 50 embedded runtime archives, in addition to Android app code, native libraries and assets. The table identifies observed binary metadata and upstream candidates rather than claiming that matching source for every binary has been obtained. Public license text copies in [upstream-reference](../licenses/volgawin/upstream-reference/) are reference notices, not a complete source offer/redistribution grant.

| Component | Observed / подтверждено | Relevant upstream / license | Distribution follow-up |
|---|---|---|---|
| Winlator Mali Bionic | 1.2.1; archived modified native source, original Java/Dex/runtime | [historical upstream](https://github.com/GunaCharanTeja/WinlatorMali/tree/bionic-mali-1.2.1), original MIT notice | Establish exact Java/Dex and all native revisions. Not a blanket MIT for APK. |
| VolgaVK | 0.7.2A in wrapper-v2, exact library SHA matches release | [current Mesa source](../current/mesa/), [notices](../current/mesa/THIRD_PARTY_NOTICES.md) | Preserve license and notices. |
| Box64 / WowBox64 | 0.3.7, 0.4.3 | [Box64](https://github.com/ptitSeb/box64), MIT | exact binary revisions/patches, actual applicable notices; no claim found matching tags |
| FEX | 2508, 2601, 2605, hybrid-x86 | [FEX](https://github.com/FEX-Emu/FEX), MIT notices at release tags | exact hybrid revisions, dependencies and notices |
| DXVK / D8VK | 1.5.5–2.3.1, Async/Sarek variants, D8VK 1.0 | [DXVK](https://github.com/doitsujin/dxvk), [Sarek](https://github.com/The412Banner/dxvk-sarek), [D8VK](https://github.com/AlpyneDreams/d8vk), zlib/libpng license | identify exact forks, include correct notices |
| VKD3D | 2.8 and 2.14.1 | [VKD3D-Proton](https://github.com/HansKristian-Work/vkd3d-proton), LGPL-2.1 text | verify exact build, corresponding sources / applicable LGPL obligations |
| GameNative Wrapper | wrapper-v2 reports Unified Vulkan Wrapper 1.3.303 BCn & Mali Optimized; actual VolgaVK embedded | [GameNative](https://github.com/utkarshdalal/GameNative), [wrapper catalog](https://github.com/The412Banner/winlator-contents/blob/main/wrappers.json) | exact Wrapper revision, its libraries and licenses unresolved |
| BCn / Leegao | WinMali-Dev/Fcharan modifications, legacy version 5c168f4 | [Leegao bcn_layer](https://github.com/leegao/bcn_layer) | exact modified sources and notices |
| Wine / root filesystem | bundled imagefs and container pattern, SDL/GLib/GStreamer/PulseAudio and other libs | [Wine](https://gitlab.winehq.org/wine/wine), [GStreamer](https://gstreamer.freedesktop.org/), individual component licenses | full build manifest and corresponding sources/patches not supplied |
| FFmpeg | libavutil.so.59.39.100, libavcodec.so.61.19.101; compiled with --enable-gpl --enable-version3 --enable-libx264 --enable-libx265 --enable-shared | [FFmpeg licensing](https://ffmpeg.org/legal.html) | GPLv3 configuration confirmed; matching source, flags, linked codec sources/notices required |
| RootFS codecs and libraries | x265 4.1, x264 0.164.x, Readline 8.2, GMP 6.3.0, GnuTLS 3.8.9, GStreamer 1.26.1, GLib 2.84.1, libpulse 13.0, ALSA 1.2.14, OpenSSL 3.6.0-dev | varied GPL/LGPL/permissive licenses | full component/patch manifest, exact source and license obligations |
| patchelf / PRoot / talloc / SwiftShader decoder | archived source files | [supplemental notices](../licenses/volgawin/README.md) | license texts supplemented; exact corresponding build and static-link obligations pending |
| Android Java/native dependencies | Conscrypt, junixsocket 2.6.0, zstd-jni 1.5.2-3 etc | individual upstream notices | complete dependency inventory and exact versions |
| Inter font | OFL notice present | SIL OFL 1.1 | preserve notice |
| Pale Moon | 34.3.0, build 20260530090456 | [redistribution terms](https://www.palemoon.org/redist.shtml), MPL 2 plus branded distribution conditions | verify unchanged package and branded redistribution |
| dgVoodoo | bundled configurator, copyright dgVoodoo | [official terms](https://dgvoodoo2.dege.freeweb.hu/dgVoodoo2/ReadmeGeneral_page/) | exact version and redistribution terms unresolved |
| nGlide | 2.10, six DLLs | [vendor](https://www.zeus-software.com/downloads/nglide) | verify exact redistribution grant |
| Microsoft VC++ 2010 | 8 Microsoft DLLs, both architectures | [Microsoft VC++ redistribution guidance](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files) | confirm license-qualified distribution or omit |
| Microsoft DirectX | 96 D3DX/D3DCompiler/D3DCSX DLLs across architecture directories; Microsoft PE metadata | [Microsoft DirectX setup guidance](https://learn.microsoft.com/en-us/windows/win32/dxtecharts/directx-setup-for-game-developers) | confirm actual redistribute rights/install mechanism or omit |
| Qualcomm Adreno v819 | nested adrenotools-v819 archive metadata explicitly identifies Quest 2 extraction, Qualcomm Vulkan 1.4.303, author Pipetto-crypto; additional vendor binary libraries | no redistribution grant verified | **HOLD** — exclude from any new public distribution or obtain documented permission; this is not Turnip |

## Next actions / Что нужно сделать

1. Obtain exact build recipes, version pins, patches and source for GPL/LGPL components. Generic upstream links do not establish corresponding source. Preserve every original notice.
2. Verify distribution terms for vendor binaries, Microsoft libraries, dgVoodoo, nGlide and other restricted assets. If rights are unavailable, omit them from a future public build and give users an authorized way to obtain optional components themselves. Never remove notices or automatically download unlicensed runtime fragments.
3. Retain the full historical APK, Lite and Build kits in the private archive. A public repository exposes published Release assets; review draft/quarantine strategy before visibility changes. Do not alter original APK/tag or assert that supplementary license files cure the historical binary packaging.
4. Future public VolgaWin packages should be built from auditable complete source, include per-component notices and exact source references, and be independently tested and hashed before distribution.

Сборка VolgaWin не считается готовой к открытому распространению. Внутренний драйвер 072A проверен по хэшу, но права на весь APK и полнота соответствующего исходного кода сторонних компонентов не подтверждены. Исторические файлы и теги сохраняются.
