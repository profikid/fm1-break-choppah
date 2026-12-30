# CHOPPAH Ecosystem Watch — 30 December 2026

**Window:** 29 Dec 2026 08:42 – 30 Dec 2026 08:42 Europe/Amsterdam.

## Executive totals

| Measure | Total |
|---|---:|
| Cumulative independent public mentions | ≥13 (incomplete lower bound) |
| Cumulative distinct feature requests | ≥10 (incomplete lower bound) |
| New independent mentions in 24h | 0 verified |
| New feature requests | 0 |
| Repeats with new activity | 0 verified |

## Biggest development: CHOPPAH 2.1

CHOPPAH 2.1 was released 29 December. It adds an Akai S950-style cyclic stretch mode as the fourth HALF SPEED mode, adds MIDI sync without note messages, steadies stacked effects and removes two-unit LINK.

- [Release notes commit](https://github.com/profikid/fm1-break-choppah/commit/df293381d0112eaa99006aa88ab0bfe11ce2c5e0)
- [S950 merge](https://github.com/profikid/fm1-break-choppah/commit/fe4c41b3ed284e29f82fe2cc1893394590640840)
- [S950 implementation](https://github.com/profikid/fm1-break-choppah/commit/ca58a2e2609389d454fb005439e0abd9f796b03a)

Maker notes say S950 was tried by Laurens; this is not independent hardware validation.

## Original repository: 30 December changes

- 03:54 UTC: removed 19 CH_* feature switches; device image unchanged byte-for-byte. [Commit](https://github.com/profikid/fm1-break-choppah/commit/1ad9246847895631b0bee24bd7cd2f7f5240e756)
- 03:37 UTC: corrected MIDI clock START handling after silence. The commit says the test has not yet been tried on an FM-1. [Commit](https://github.com/profikid/fm1-break-choppah/commit/772650548ea81572a7e21ad92a8c803b83e30617)

## Project scorecard

| Project | Classification | Country | Latest evidence / status |
|---|---|---|---|
| [CHOPPAH](https://github.com/profikid/fm1-break-choppah) | Original | Netherlands | v2.1 released 29 Dec; active upstream |
| [Dembow](https://github.com/laurorobles/fm1-dembow-choppah) | Independent derivative | Mexico | No in-window commit; latest sampled 25 Nov |
| [LOAF BREAKER](https://github.com/FLEXOR-R/loaf-breaker) | Independent derivative | France | Latest sampled commits 28 Dec are branding/site-only; v1.0.1 remains latest release |
| [NyxOverBreaker](https://github.com/nyxover/loaf-breaker) | Downstream | France | No in-window commit; latest sampled 6 Dec |
| [SMK37 Pro](https://github.com/anilalperoner/choppah-smk37-pro) | Independent device port | Türkiye | No in-window commit; latest sampled 2 Dec |
| [KUBYZ BREAKER](https://github.com/fortunto2/kubyz-breaker) | Downstream | Unknown | No in-window commit; latest sampled 1 Dec |
| [KRATER-KAT](https://github.com/Julian071799/KRATER-KAT) | Independent CHOPPAH-inspired | Unknown | Released v1.0.0; no in-window commit, latest sampled 20 Dec |
| [CHOPPAH BOY](https://github.com/profikid/choppah-boy) | Affiliated | Brazil / Netherlands | No in-window commit; excluded from independent totals |

LOAF's 28 Dec commit explicitly says its changes are artwork/site only, with no firmware file: [commit](https://github.com/FLEXOR-R/loaf-breaker/commit/579b3027ed26b51adc7595844e323d82703efd62).

## Adoption and metrics

- Firmware Hub reports **2,844 installs** for CHOPPAH 2.1 and 34 GitHub stars: [listing](https://thefirmwarehub.com/firmware/choppah/).
- DJGoons lists v2.1 dated 29 Dec and 36 GitHub stars: [listing](https://djgoons.com/firmware/m-vave-fm-1).
- Altstrument's 28 Dec snapshot reports 34 stars, 9 forks (3 active), 1 watcher, 6 contributors, 47 closed / 5 open issues, 231/252 PRs merged: [project stats](https://altstrument.org/firmware/m-vave-fm-1/choppah).
- The 34/36 star discrepancy is retained, not averaged. Hub installs are not unique people/devices. No fresh release-asset download totals were verified.

## Independent community coverage

No new qualifying CHOPPAH-specific Reddit post/comment, YouTube video/comment, indexed Instagram item or forum post was verified in the window. Official M-VAVE open-firmware content and general FM-1 content are not counted as CHOPPAH mentions.

## Feature requests

No new requests. S950 is a maker-shipped feature; MIDI clock correction is a bug fix. Neither is counted as an external feature request.

## Coverage and limitations

Seven source families searched: GitHub, Firmware Hub, Mutant/catalogues, other firmware directories, Reddit, YouTube and publicly indexed Instagram/general web. GitHub sampling: up to 8 recent commits for each of 8 repositories. This is not exhaustive of branches, reviews, issue comments, contributors or release downloads. Instagram is limited to public indexed content; private accounts, Stories and unindexed Reels are inaccessible. Zero results do not prove no activity.

## Interpretation

The important adoption signal today is a fresh upstream release with a significant new S950-inspired stretch capability, not a rise in independently verified community discussion. CHOPPAH 2.1 is listed by catalogues, but install counts remain non-unique catalogue counters. Derivative activity is quieter: no in-window firmware changes were found in the sampled derivative repositories.

## Next signals

1. Physical FM-1 validation of 2.1 S950 mode and MIDI clock behavior.
2. Whether catalogue installs continue after 2.1 publication.
3. LOAF 1.0.1 and Dembow release activity.
4. SMK37 Pro and NyxOverBreaker maintenance.
5. New independent creator posts and external contributors.
