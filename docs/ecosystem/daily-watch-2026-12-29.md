# CHOPPAH Ecosystem Watch — 2026-12-29

**Window:** 2026-12-28 08:11 to 2026-12-29 08:11 Europe/Amsterdam.

## Executive totals

- Cumulative independent public mentions: **≥13** (incomplete historical lower bound).
- Cumulative distinct feature requests: **≥10** (incomplete historical lower bound).
- New independent mentions in last 24h: **0 verified**.
- New feature requests: **0 verified**.
- Previously tracked mentions with new activity: **0 verified**.
- Active independent derivative products: **3** (Dembow, LOAF, SMK37 Pro; activity status is not a user count).
- Independent inspired creator project: **KRATER-KAT**.
- Downstream derivatives: **NyxOverBreaker, KUBYZ BREAKER**.
- Affiliated: **CHOPPAH BOY**, excluded from independent adoption totals.
- Source families queried: **7** — GitHub, Firmware Hub, Mutant/catalogue indexes, FW Radar, Reddit, YouTube, publicly indexed Instagram/general web.

Historical totals are lower bounds because earlier mention/request records are incomplete. Do not treat catalogue installs or GitHub downloads as unique users.

## Project developments

### Original CHOPPAH — Netherlands

PR #308 merged at 2026-12-29 06:26:56 UTC. It fixes pack install/delete/snapshot restore so unused banks are always cleared, including banks that contain an overlay, loops or one-shots but no breaks reported by INFO. A regression test covers an overlay-only bank being cleared by a smaller plain pack.

- Commit: https://github.com/profikid/fm1-break-choppah/commit/46f6ca460f12b0c2bc5699a14232cfa6317aa975
- Classification: original.
- This is meaningful upstream pack-management correctness work, not independent adoption.

### LOAF BREAKER — France

Latest sampled commit: 2026-12-28 22:35:25 UTC. It updates Firmware Hub card / README banner imagery; commit explicitly says no firmware file. Latest release remains 1.0.1 (2026-12-26).

- Commit: https://github.com/FLEXOR-R/loaf-breaker/commit/579b3027ed26b51adc7595844e323d82703efd62
- Release history: https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker
- Classification: independent derivative.

### Other lineage projects

- Dembow Choppah (Mexico): latest sampled commit 2026-11-25, v0.2.2 splash branding; no commit in today's window.
- NyxOverBreaker (France; downstream of LOAF): latest sampled commit 2026-12-06.
- CHOPPAH-SMK37-PRO (Türkiye; independent device port): latest sampled commit 2026-12-02.
- KUBYZ BREAKER (downstream of LOAF): latest sampled commit 2026-12-01.
- KRATER-KAT (independent CHOPPAH-inspired creator project, not a code fork): latest sampled commit 2026-12-20.
- CHOPPAH BOY (affiliated PortMaster project): latest sampled commit 2026-12-16; excluded from independent adoption.

No new independent derivative release or new external contributor was verified.

## Distribution and metrics

- The Firmware Hub CHOPPAH detail page reports **2,740 installs** and **34 GitHub stars**.
- Firmware Hub homepage reports LOAF BREAKER 1.0.1 with **2,138 installs** and **401 weekly installs**.
- FW Radar reports CHOPPAH **3,945 GitHub release downloads** and LOAF **3,727 release downloads**.
- Altstrument's 2026-12-28 CHOPPAH GitHub snapshot reports **34 stars, 9 forks (3 active), 1 watcher, 6 contributors, 1,685 commits, 47 closed / 5 open issues, and 231/252 PRs merged**.

Sources:
- https://thefirmwarehub.com/firmware/choppah/
- https://thefirmwarehub.com/
- https://fwradar.com/p/m-vave-fm-1/custom-firmware
- https://altstrument.org/firmware/m-vave-fm-1/choppah

These are provider snapshots, not daily deltas or unique-user counts. Keep source-specific values separate.

## Community coverage and feature requests

No new qualifying CHOPPAH-specific independent post/comment, YouTube item or publicly indexed Instagram item was verified. A Reddit post dated 2026-12-28 about the stock FM-1 updater not detecting a device was surfaced, but it does not mention CHOPPAH or a descendant and is excluded:
https://www.reddit.com/r/MVaveFM1/comments/1yvw5ur/mon_mvave_fm1_nest_pas_reconnu_par_le_logiciel_de/

No new feature request was verified. The historical KRATER-KAT external sample-storage/import request remains in the tracker, with no new activity found today. Bug reports and fixes are not feature requests absent a desired capability.

## Lineage classifications

- Original: CHOPPAH — https://github.com/profikid/fm1-break-choppah
- Independent derivative: Dembow — https://github.com/laurorobles/fm1-dembow-choppah
- Independent derivative: LOAF BREAKER — https://github.com/FLEXOR-R/loaf-breaker
- Downstream derivative: NyxOverBreaker — https://github.com/nyxover/loaf-breaker
- Independent device port: SMK37 Pro — https://github.com/anilalperoner/choppah-smk37-pro
- Downstream derivative: KUBYZ BREAKER — https://github.com/fortunto2/kubyz-breaker
- Independent inspired project, not a code fork: KRATER-KAT — https://github.com/Julian071799/KRATER-KAT
- Affiliated/excluded from independent totals: CHOPPAH BOY — https://github.com/profikid/choppah-boy
- WASP CHOPPER remains an unverified Mutant candidate with no established CHOPPAH ancestry.

## Coverage limits

GitHub commit retrieval sampled up to five recent commits for eight repositories. Issues/PR search queried five principal repositories with top 10 results each for the date window and returned no matching updated issues/PRs. This is not a full branch, review-comment, watcher or contributor audit. Instagram excludes private accounts, Stories and unindexed Reels; YouTube comments and Reddit timestamps are incomplete. Zero found is not proof of zero activity.

## Next signals

1. CHOPPAH 2.0 pack install/delete fix in real-device testing.
2. Consistent daily catalogue snapshots for CHOPPAH and LOAF.
3. Dembow's next release and SMK37 Pro beta progress.
4. New independent creator projects and actual physical-device validation.
5. External contributors to upstream CHOPPAH, separately from maintainer activity.
