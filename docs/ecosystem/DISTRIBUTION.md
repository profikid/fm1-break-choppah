# CHOPPAH distribution register

**Last checked:** 2026-12-25  
**Canonical release/source:** [GitHub v2.0 release](https://github.com/profikid/fm1-break-choppah/releases/tag/v2.0) · [CHOPPAH install](https://choppah.app/install/) · [manual](https://choppah.app/manual/)

Status meanings:
- **Live 2.0:** the release or site was directly verified at 2.0.
- **Stale 1.6:** the public listing still identifies 1.6.
- **Pending manual publish:** the repository has a workflow for the service, but it needs a manual dispatch or external maintainer action.
- **Unverified:** the current version could not be independently confirmed.

## Canonical release

| Surface | Status | Evidence / action |
|---|---|---|
| GitHub Releases | Live 2.0 | Tag `v2.0`, published 25 Dec 2026. Assets include `choppah-2.0.fwsc`, `choppah-2.0-app.bin`, `SHA256SUMS`, size report and screen archive. |
| GitHub release verification | Passed | Firmware build and provenance/checksum verification jobs succeeded. |
| choppah.app | Live 2.0 | Release workflow's site build and `The site to choppah.app` deployment step succeeded from tag `v2.0`. Installer and emulator should be treated as the canonical 2.0 web distribution. |
| Root README / firmware.json / release notes | Updated | README says 2.0 is released; `firmware.json` contains the 2.0 description; `docs/hub/notes_v200.md` contains the release notes. |

**Known release workflow issue:** the optional extras job failed its host screenshot expectations for `split`, `split_view` and `stretch_seq`. It still generated and attached the screen archive and size report. The firmware build and verification passed, and the choppah.app site deployment passed. This does not constitute physical FM-1 validation.

## Firmware hubs and catalogues

| Service | Entry | Status on 2026-12-25 | Next action |
|---|---|---|---|
| The Firmware Hub | https://thefirmwarehub.com/firmware/choppah/ | **Stale 1.6** | Refresh the CHOPPAH listing/package from the signed v2.0 release. Confirm the installed package and displayed version. |
| mutant.cloud | https://mutant.cloud/#/p/choppah | **Stale 1.6** | Run [the mutant.cloud workflow](https://github.com/profikid/fm1-break-choppah/actions/workflows/mutant.yml) manually with input tag `v2.0`. It is intentionally manual because release events created with `GITHUB_TOKEN` do not trigger other workflows. |
| SloppyLoops | https://sloppyloops.io/hub/m-vave/fm-1/break-choppah | **Stale 1.6** | Request maintainer refresh of firmware package, description, browser emulator and install link. |
| FM-1 Emulator | https://fm1-emulator.atst.tools/ | **Unverified** | Recheck after The Firmware Hub refresh; confirm the emulator boots the 2.0 package, not merely that CHOPPAH is indexed. |
| fm1-editor.com | https://fm1-editor.com/firmware/ | **Unverified** | Check the listing card, version, screenshot and canonical release link. |
| Firmware Hero | https://firmwarehero.com/projects/choppah | **Stale 1.6** | Refresh latest-release metadata and feature summary. |
| Reverbose | https://reverbose.com/f/fm1-break-choppah | **Stale 1.6** | Refresh latest release, downloads and description; its long description already contains some 2.0 copy. |

## Discovery directories and comparison indexes

| Directory | Link | Status / action |
|---|---|---|
| awesome-fm-1 | https://github.com/cicloid/awesome-fm-1 | Update version and current feature description. |
| awesome-music-gear-firmware | https://github.com/Lapin/awesome-music-gear-firmware | Check whether CHOPPAH is listed; update if present. |
| FM-1 Firmware Atlas | https://github.com/wero1414/atlas-fm-1 | Reconcile feature comparison against 2.0; distinguish implemented from physically validated. |
| aroum FM-1 Resource Hub | https://github.com/aroum/fm1-custom-fw | Update firmware directory and description. |
| Mooring catalogue | https://github.com/cicloid/awesome-fm-1/issues/16 | Historical reference; recheck whether a live entry exists. |

## Release checklist

- [x] Publish GitHub tag `v2.0` and release binaries.
- [x] Publish release notes and SHA256 checksums.
- [x] Build and deploy the 2.0 release site to choppah.app.
- [ ] Manually dispatch mutant.cloud workflow with `v2.0`.
- [ ] Refresh The Firmware Hub and confirm its signed package is 2.0.
- [ ] Refresh SloppyLoops and its embedded emulator.
- [ ] Confirm FM-1 Emulator boots the 2.0 package.
- [ ] Refresh Firmware Hero, Reverbose and fm1-editor.com.
- [ ] Update community discovery and comparison directories.
- [ ] Fix optional host screenshot scenarios and rerun release extras.
- [ ] Complete physical FM-1 acceptance and publish the evidence.

A listing is not an install count. Only report downloads, plays or installs when the platform exposes a metric and the observation date is recorded. Do not add platform metrics together unless their definitions and deduplication are known.
