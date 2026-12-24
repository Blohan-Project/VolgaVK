# Publication gate / Условия открытия всего репозитория

Status: **private; public release not approved.** The owner selected preparing this repository rather than creating a second public project. This document is a checklist, not permission to change repository visibility.

## Completed

- Owner approved MIT for original project-owned code, scripts and docs. [Scoped LICENSE](../LICENSE); all upstream licences preserved. The original Probe build asset folder now has MIT notice for future builds; historical APKs remain unchanged.
- Exact available source archives audited against Git objects; full 0.7.1 Mesa restored, original 0.5-clean build scripts and checksums restored. See [release provenance](../manifests/release-provenance.json).
- Current archive documentation no longer links to private Library references. Historical commit contents and authorship records are unchanged.
- Current 37 release files match recorded SHA-256; [verification tool](../tools/verify_release_assets.py) can recheck locally.

## Outstanding

- The full historical VolgaWin APK includes third-party runtime assets with unresolved rights and incomplete exact corresponding source. See [component matrix](VOLGAWIN_COMPONENTS.md). This prevents publishing all historical binary releases as-is.
- Exact 0.6.1 no-X11 driver source and initial Test-0.6 app source are not recovered. Test-0.6 embeds the same 0.6.1 binary, not the MT6897 X11 package. Historical prebranding Probe 1.0.0 reproduces probe source, but exact prebranding 072A driver source is not independently recovered. Patches and original instructions for adjacent versions are archived; no claim of a bit-identical reconstruction.
- Historical Git revisions still retain non-public resource references and ordinary author email metadata. Updating HEAD does not erase prior commits. Owner must evaluate disclosure before public visibility; no history rewrite authorized.
- The current recommended driver and Probe use verified source and notices; exact original binaries have not been independently rebuilt from clean source in this phase, and physical game/rendering tests remain limited.

## One-repository release quarantine proposal

Before changing repository visibility, with owner approval, keep the historical prereleases **unpublished drafts** wherever GitHub supports reverting them to draft without losing their files; preserve original tags and verified copies of every asset. Only the reviewed 0.7.2A driver and Probe 1.0.1 are the candidate public pair, pending final licensing/notice review and owner approval. GitHub's [official CLI](https://cli.github.com/manual/gh_release_edit) supports editing a release draft flag; verify on the actual private repository and do not delete assets, repoint tags, change source history or silently republish drafts. If draft conversion is not supported, stop and agree on a separate private archive before any removal.

Draft status affects release downloads, **not the git history or tags**. A public Git repository exposes all its code history. This option does not hide old source references/author metadata; it addresses historical binary distribution risk only.

## Кратко

- Сохраняем единый репозиторий и оригинальные теги.
- Не открываем непроверенные APK и архивы. Предлагаем оставить 21 исторический prerelease черновиками, два актуальных драйвер/Probe оценить отдельно. Ни один старый релиз пока не переведён в черновик.
- До публичного открытия требуется решение владельца по метаданным истории и подтверждение итогового списка публикации.
- Не обещаем сертификацию Vulkan, игровой Present или прирост производительности.
