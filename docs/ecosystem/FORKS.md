# CHOPPAH forks and derivatives

**Last checked:** 2026-12-12  
**Canonical upstream:** https://github.com/profikid/fm1-break-choppah

This register distinguishes GitHub fork metadata from projects that have become meaningful derivatives. A fork relationship alone is not proof of active development, independent users or a maintained release.

## Direct GitHub forks

GitHub's repository page showed **4 forks** at the time of the snapshot. The public repository search surfaced the following four fork repositories:

| Repository | Link | Classification | Current interpretation |
|---|---|---|---|
| johnnyboss/fm1-break-choppah | https://github.com/johnnyboss/fm1-break-choppah | Direct fork | Fork exists; no independent product identity or active derivative confirmed in this snapshot. |
| leonardoMirabal/fm1-break-choppah | https://github.com/leonardoMirabal/fm1-break-choppah | Direct fork | Fork exists; no independent product identity or active derivative confirmed in this snapshot. |
| swe24-phon/MVAVE-fm1-snd-slicr | https://github.com/swe24-phon/MVAVE-fm1-snd-slicr | Direct fork / renamed repo | Fork lineage surfaced in repository search; inspect commit history before assigning derivative status. |
| onlineOften/choppah_dxGreen | https://github.com/onlineOften/choppah_dxGreen | Direct fork / renamed repo | Fork lineage surfaced in repository search; inspect commit history before assigning derivative status. |

**Do not count these four as four active forks.** They are four GitHub fork records; meaningful divergence and maintenance remain unverified.

## Known derivatives and downstream projects

| Project | Link | Relationship | Notes |
|---|---|---|---|
| FM1-Dembow-Choppah | https://github.com/laurorobles/fm1-dembow-choppah | Independent derivative | Dembow-oriented CHOPPAH variant. Also surfaced in Mutant's catalogue. |
| LOAF BREAKER | https://github.com/FLEXOR-R/loaf-breaker | Independent derivative / major fork | A distinct break-performance firmware derived from the CHOPPAH lineage, with its own features and release history. Listed on SloppyLoops. |
| NyxOverBreaker | https://github.com/nyxover/loaf-breaker | Downstream LOAF BREAKER derivative | Fork of the LOAF lineage; keep separate from direct CHOPPAH forks. |
| CHOPPAH-SMK37-PRO | https://github.com/anilalperoner/choppah-smk37-pro | Device-oriented derivative | CHOPPAH-derived project targeting the SMK37 Pro; surfaced as its own repository and Mutant entry. |
| AFFINE | https://github.com/InigoHernandez/affine | Possible derivative | Previously surfaced as a downstream CHOPPAH/LOAF-related project. Reconfirm lineage and current activity before treating as active. |

### Newly indexed downstream derivative — 2026-12-12

| Project | Link | Relationship | Notes |
|---|---|---|---|
| KUBYZ BREAKER | https://github.com/fortunto2/kubyz-breaker | Downstream derivative of LOAF BREAKER (therefore CHOPPAH lineage) | Independent creator project by fortunto2. Replaces record breaks with ten original kubyz recordings; adds 13 modes, 64 patterns and four-channel USB audio. Firmware Hub lists v1.0.3 and 3 installs at its last indexed snapshot. First recorded in this tracker: 2026-12-12; actual project/release dates predate discovery. |

## Related but not independent adoption

| Project | Link | Relationship | Counting rule |
|---|---|---|---|
| CHOPPAH BOY | https://github.com/profikid/choppah-boy | Affiliated handheld/PortMaster adaptation | Keep in the ecosystem map, but exclude from independent derivative/adoption totals. |
| CHOPPAH original | https://github.com/profikid/fm1-break-choppah | Upstream project | Never count as a fork or independent adoption. |

## Activity review protocol

For each repository, update these fields during a weekly review:

- Latest commit date and commit count in the review window.
- Whether code or firmware behaviour materially differs from upstream.
- Whether it has its own release/tag, documentation, screenshots or users.
- Whether the maintainer explicitly identifies CHOPPAH as its base.
- Whether it is a direct fork, a fork of a derivative, a port, or only a related project.

Suggested statuses: active derivative, maintained fork, dormant fork, archived, possible lineage, affiliated project, unverified.

A GitHub fork count is a repository metric, not a user count. Do not treat stars, forks, catalogue listings or social likes as installed devices.


## Daily lineage update — 2026-12-20

| Project | Link | Relationship | Country | First seen | Latest seen | Status |
|---|---|---|---|---|---|---|
| KRATER-KAT | https://www.reddit.com/r/MVaveFM1/comments/1yoex53/i_wanted_an_sp404_in_my_pocket_so_i_made_this_for/ | Independent CHOPPAH-inspired FM-1 creator firmware; lineage declared by creator in Reddit post | Unknown | 2026-12-19 | 2026-12-19 | Work in progress; no public repo or release verified; do not count as shipped installable derivative |

Creator u/Still_North_9969 says they built KRATER-KAT after falling in love with CHOPPAH, targeting live hip-hop sampling with independently controlled drums/melodies, quantized slices and scratches. This qualifies as a new independent CHOPPAH mention and an emerging derivative project, but not verified distribution/adoption. Keep separate from the three established independent derivative products until source/release evidence appears.


## Daily lineage update — 2026-12-21

- **LOAF BREAKER** (FLEXOR-R/loaf-breaker), independent derivative, France: catalogue now lists **0.9.137** in the 20 Dec 2026 update (prior indexed version 0.9.136). The repository also recorded commit 6ef8e77 on 20 Dec adding an Atelier card for the custom GabberKix build. Latest seen: 2026-12-20. Sources: https://fm1-editor.com/firmware/ and https://github.com/FLEXOR-R/loaf-breaker/commit/6ef8e77a44a82237a659a828acd351f779486cd3 .
- **KRATER-KAT** remains an emerging CHOPPAH-inspired independent creator project, first seen 2026-12-19. Its creator's 20 Dec follow-up discussed a planned “DAY SHIFT” pack for The Firmware Hub; publication was not confirmed in this 21 Dec check. No public source repository or installable firmware was found. Latest seen: 2026-12-20. Do not count as a released derivative or verified install.
- No new independent/downstream derivative lineage was established in the 20–21 Dec review window. CHOPPAH BOY remains affiliated and excluded from independent adoption totals.


## Daily lineage update — 2026-12-22

| Project | Link | Relationship | Country | First seen | Latest seen | Status |
|---|---|---|---|---|---|---|
| KRATER-KAT | https://github.com/Julian071799/KRATER-KAT | Independent CHOPPAH-inspired creator firmware; creator explicitly credits CHOPPAH, but says code is built on fm1-base rather than a CHOPPAH fork | Unknown | 2026-12-19 | 2026-12-21 | Released v1.0.0; free .fwsc at https://github.com/Julian071799/KRATER-KAT/releases/tag/v1.0.0; creator reports testing on physical FM-1 |

KRATER-KAT moved from WIP to released project status on 2026-12-21. Its v1.0.0 bank contains 8 drum loops, 8 melodies and 8 scratches; creator says recording, saving and sample import are not yet available. Do not classify it as a code fork of CHOPPAH: it is an independent creator project inspired by CHOPPAH and built on fm1-base. New public release announcement: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ . Original inspiration post and creator lineage clarification: https://www.reddit.com/r/MVaveFM1/comments/1yoex53/i_wanted_an_sp404_in_my_pocket_so_i_made_this_for/ .

- LOAF BREAKER latest seen 2026-12-22, still version 0.9.137; no newer release verified. Version notes: https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker .
- Dembow Choppah latest indexed listing seen 2026-12-22, version 0.2: https://sloppyloops.io/hub/m-vave/fm-1/dembow-choppah?preset=1 . No new release/commit verified in the exact window.
- No new lineage project verified for NyxOverBreaker, SMK37 Pro, KUBYZ BREAKER or CHOPPAH BOY. CHOPPAH BOY remains affiliated and excluded from independent adoption totals.


## Daily lineage update — 2026-12-23

- **KRATER-KAT** remains released at v1.0.0. Latest seen: 2026-12-23, based on new community comments on its release thread. The project is an independent CHOPPAH-inspired creator firmware, not a CHOPPAH code fork. Repository: https://github.com/Julian071799/KRATER-KAT ; release: https://github.com/Julian071799/KRATER-KAT/releases/tag/v1.0.0 .
- New community suggestion on the existing KRATER-KAT release thread: add USB-stick support or an SD-card modification for external sample storage/import. This is a feature request for KRATER-KAT, not CHOPPAH. Evidence: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ .
- **LOAF BREAKER** remains 0.9.137. Firmware Hub currently shows approximately 1,753–1,759 installs across separate crawls and 310–316 weekly installs; preserve the inconsistent snapshots rather than deriving a daily growth figure. Sources: https://thefirmwarehub.com/firmware/loafbreaker/ and https://thefirmwarehub.com/?view=list .
- **CHOPPAH** Firmware Hub listing reports 2,147 installs for 1.6 in the current crawl: https://thefirmwarehub.com/firmware/choppah/ . This is cumulative catalogue installs, not unique devices or a 24-hour delta.
- No new release or substantive development was verified for Dembow, NyxOverBreaker, SMK37 Pro, KUBYZ or affiliated CHOPPAH BOY during this window. CHOPPAH BOY remains excluded from independent adoption.


## Daily lineage update — 2026-12-25

- No new independent/downstream derivative or installable creator project verified in the 24 Dec 08:05–25 Dec 08:05 window.
- **KRATER-KAT** remains an independent CHOPPAH-inspired project, not a CHOPPAH code fork; its v1.0.0 is listed on The Firmware Hub. Community replies about sample import and its catalogue listing are dated 23 Dec and are not new in the 25 Dec window. Repository: https://github.com/Julian071799/KRATER-KAT ; listing: https://thefirmwarehub.com/firmware/kraterkatvol01dayshift/ .
- **NyxOverBreaker** remains a downstream LOAF BREAKER derivative. Latest surfaced commit is the 6 Dec build-artifact rename, not activity in today's window: https://github.com/nyxover/loaf-breaker/commit/5d99ffe6a078b0f5b5806b1a59622d1588101c42 .
- **SMK37 Pro** remains an independent device port. Its repository links two reusable ecosystem tools: https://github.com/anilalperoner/smk37-first-backup and https://github.com/anilalperoner/smk37-porting-guide ; no evidence these constitute additional firmware derivatives.
- **KUBYZ BREAKER** remains downstream of LOAF; recent surfaced analytics instrumentation is older than today's window and measures page/try/install actions, not people: https://github.com/fortunto2/kubyz-breaker .
- CHOPPAH BOY remains affiliated and excluded from independent adoption totals.


## Daily lineage update — 2026-12-27

- **LOAF BREAKER** (France; independent derivative): released **1.0.0 on 2026-12-26**. The first-install settings-isolation fix prevents CHOPPAH's persisted settings being interpreted as LOAF settings. Associated VST/site and testing/documentation updates were committed the same day. Evidence: [1.0.0 release](https://github.com/FLEXOR-R/loaf-breaker/commit/9fdbb2bdce9d95de553d74b4031b2924c33e37eb), [compatibility fix](https://github.com/FLEXOR-R/loaf-breaker/commit/b5832f5652129a57e484b2251c6df53bcbee3739), [VST notes](https://github.com/FLEXOR-R/loaf-breaker/commit/f8e7c29ec6f3f25236c830ecc96474a87f3d7194). Latest seen 2026-12-26; active.
- Dembow (Mexico): latest sampled commits 2026-11-25; no new activity verified.
- NyxOverBreaker (France; downstream of LOAF): latest sampled commits 2026-12-06; no new activity verified.
- SMK37 Pro (Türkiye; independent device port): latest sampled commits 2026-12-02; README documents backup/restore and CHOPPAH → stock V016 → CHOPPAH round-trip testing; not independently retested in this window.
- KUBYZ BREAKER (downstream of LOAF): latest sampled commits 2026-12-01; no new activity verified.
- KRATER-KAT (independent CHOPPAH-inspired project, not a code fork): latest sampled commit 2026-12-20; no new activity verified.
- CHOPPAH BOY remains affiliated PortMaster work and is excluded from independent adoption. No new verified lineage project found. WASP CHOPPER remains an unverified Mutant candidate; no ancestry evidence to reclassify it.


## Daily lineage update — 2026-12-27

- **LOAF BREAKER** (France; independent derivative): released **1.0.0 on 2026-12-26**. First-install settings-isolation fix prevents CHOPPAH persisted settings being interpreted as LOAF settings. Release: https://github.com/FLEXOR-R/loaf-breaker/commit/9fdbb2bdce9d95de553d74b4031b2924c33e37eb ; fix: https://github.com/FLEXOR-R/loaf-breaker/commit/b5832f5652129a57e484b2251c6df53bcbee3739 ; VST/site update: https://github.com/FLEXOR-R/loaf-breaker/commit/f8e7c29ec6f3f25236c830ecc96474a87f3d7194 . Latest seen 26 Dec; active.
- Dembow (Mexico): latest sampled commits 25 Nov; no new activity verified. NyxOverBreaker (France, downstream of LOAF): latest sampled commits 6 Dec; no new activity. SMK37 Pro (Türkiye, independent device port): latest sampled commits 2 Dec; README documents backup/restore and CHOPPAH → stock V016 → CHOPPAH round-trip test, not independently retested today. KUBYZ (downstream of LOAF): latest sampled commits 1 Dec. KRATER-KAT (independent inspired project, not code fork): latest sampled commit 20 Dec. No new activity verified for these.
- CHOPPAH BOY remains affiliated PortMaster work and excluded from independent adoption. No new verified lineage project found. WASP CHOPPER remains unverified; ancestry not established.


## Daily lineage update — 2026-12-28

- LOAF BREAKER (France; independent derivative): latest release 1.0.1, tag loaf-v1.0.1, dated 2026-12-26. Release page lists firmware/site/screens assets and recovery for devices already affected by the first-install settings collision: https://reverbose.com/f/loaf-breaker?tab=releases . Firmware Hub index crawls show 2,098 and 2,102 installs (409/413 weekly); these are not unique users or reliable 24h deltas: https://thefirmwarehub.com/?view=list .
- No new independent/downstream derivative or installable creator project verified in the 27 Dec 08:41–28 Dec 08:41 window. Dembow, NyxOverBreaker, SMK37 Pro, KUBYZ and KRATER-KAT remain at previously recorded activity dates; no new commit/release evidence verified today.
- CHOPPAH 2.0 remains latest; Firmware Hub detail page shows 2,650 installs and 34 stars. Index crawls show 2,621/2,630; preserve source-specific snapshots: https://thefirmwarehub.com/firmware/choppah/ and https://thefirmwarehub.com/?view=list .
- CHOPPAH BOY remains affiliated PortMaster work and excluded from independent adoption. WASP CHOPPER remains an unverified Mutant candidate with no established CHOPPAH ancestry.
