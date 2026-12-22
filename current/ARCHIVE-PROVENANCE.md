# Происхождение исходников / Source provenance

Astra / VolgaVK 0.7.2A и Probe 1.0.1:
- VolgaVK-source.zip: c44c344cb8fc7256106b39eae14bbbe60a98dd6c40fea527993cb60679a9d91d
- VolgaVK072A.zip: 5d951d4a68da0237c4f253eee497d189fbdd98f848a3938e35c2697012ff6844
- VolgaVK-Probe-101.apk: e62f52d5977c9154ec9ead52931a48832da111616a8d58dafec91023d8257073
- libvulkan_panfrost.so (identical in driver ZIP, APK and original source archive): 3582b6d9cdfc87a8467198510c85cc0e91baa39e6ec1e5c4bca38cb6326dbb5f

2495 source/dependency files copied byte-for-byte from the original archive. Excluded bundled driver binary and two test logs (probe/hostlog and probe/clog); no source edits. For building Probe, obtain the library from the matching release driver ZIP and place it in probe/lib/arm64-v8a/ as stated in the original instructions. Preserve original licenses and file headers. Software test logs remain in the original private Library archive; this does not claim independent reproduction or physical GPU validation.
