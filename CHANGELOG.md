# VolgaVK changelog / История версий

## 0.7.2A EXP / Probe 1.0.1

- Project renamed from AetherVK to VolgaVK; diagnostic labels and profile variable renamed with backward compatibility.
- Enables `implicit_others_inv` as a cache coherency diagnostic. No verified Portal fix, Vulkan conformance or FPS gain.
- Probe 1.0.1 embeds exactly the 0.7.2A packaged binary, supports both stock and custom modes, and exports reports without ADB.
- Includes perspective, blend/depth/discard, texture copying, BC formats, D24S8/D32S8, MSAA, cubemap, render-to-texture, dynamic geometry and two adapted Khronos CTS cases. Software Vulkan tests reported by Astra; latest build still requires Mali validation.

**На русском:** переименование, диагностическая инвалидация кэшей, Probe без ADB. Архивы проверены, встроенная библиотека совпала с драйвером. Полноценного теста новой версии на Mali ещё нет.

## Prior versions / Ранние версии

[Полная история обновлений Астры](https://github.com/Blohan-Project/VolgaVK/blob/astra-0.6-updates/CHANGELOG.md) • [Archive](https://github.com/Blohan-Project/VolgaVK/tree/astra-0.6-updates/astra)


