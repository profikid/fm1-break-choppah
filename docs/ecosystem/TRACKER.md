# CHOPPAH ecosystem cumulative tracker

**Tracker baseline refreshed:** 2026-12-12 08:42 Europe/Amsterdam  
**Window checked:** 2026-12-11 08:42 to 2026-12-12 08:42 Europe/Amsterdam  
**Historical completeness:** incomplete. Recoverable prior reports establish lower bounds, not a complete event archive. Never interpret these as total internet-wide counts.

## Cumulative counters (minimums)

| Measure | Count | Notes |
|---|---:|---|
| Independent public mention records | ≥7 | Carry-forward lower bound from prior reports; source-by-source historical rows were not fully preserved. |
| Distinct feature requests | ≥8 | Carry-forward lower bound; exact full itemization and independent-mention counts are not recoverable from the available archive. |
| New independent mentions in this 24h window | 0 found | No new CHOPPAH-specific independent post/comment/video was located in indexed searches. |
| New feature requests in this 24h window | 0 found | No new explicit capability request found. |
| Previously seen records with new activity | 0 found | No CHOPPAH-specific new comment activity located in the checked sources. |

## Mention tracker — recoverable records

| Record | First seen | Latest activity | Source | Platform / creator | Sentiment | Type | Status |
|---|---|---|---|---|---|---|---|
| M-001 | 2026-10-31 | historical; exact latest activity unavailable | https://www.reddit.com/r/MVaveFM1/comments/1xk6sm2/choppah_a_free_amen_break_chopper_firmware_for/ | Reddit r/MVaveFM1; multiple community participants | mixed-positive | announcement, feedback, feature requests | previously seen; comments tracked as one thread plus individual meaningful comments where recoverable |
| M-002 | 2026-11-14 | historical; exact latest activity unavailable | https://www.reddit.com/r/MVaveFM1/comments/1xvvm1i/choppau_14_is_out_bring_your_own_break/ | Reddit r/MVaveFM1; multiple community participants | mixed | release announcement, slicing criticism, compatibility question | previously seen |
| M-003 | 2026-12-12 | 2026-12-12 | https://rustman.org/projects/project-kubyz-breaker/ | rustman.org / fortunto2 | positive/creator-led | derivative project and creator project; not counted as a CHOPPAH mention or adoption of original | newly discovered lineage evidence; not an independent CHOPPAH discussion record |

The ≥7 historical mention baseline includes other independent records not individually preserved in the accessible tracker snapshot. Do not inflate this table's row count into the historical total. Exclude profikid's own promotional posts and CHOPPAH BOY from independent adoption totals.

## Feature request tracker — known normalized items

| ID | Normalized request | Label | Who / where | First seen | Latest activity | Evidence | Sentiment / status |
|---|---|---|---|---|---|---|---|
| F-001 | Add TRS MIDI clock input | explicit | Reddit participant, r/MVaveFM1 | 2026-10-31 | historical; exact latest unavailable | https://www.reddit.com/r/MVaveFM1/comments/1xk6sm2/choppah_a_free_amen_break_chopper_firmware_for/ | neutral; previously seen |
| F-002 | Add 3/16 slice-loop length | explicit | Reddit participant, r/MVaveFM1 | 2026-10-31 | historical; exact latest unavailable | same thread as F-001 | positive/creative; implemented in CHOPPAH 1.3.1; previously seen/resolved |
| F-003 | Add a sub / hoover / Reese bassline creator | explicit | Reddit participant, r/MVaveFM1 | 2026-10-31 | historical; exact latest unavailable | same thread as F-001 | exploratory; previously seen |
| F-004 | Add build/drop transitions inspired by LOAF BREAKER | explicit | Reddit participant, r/MVaveFM1 | 2026-10-31 | historical; exact latest unavailable | same thread as F-001 | positive; previously seen |

At least four further distinct requests are included in the prior ≥8 total but their exact normalized wording and individual source links are not preserved in the available history. They remain unitemized rather than being guessed. Bug reports, generic praise and compatibility questions are not promoted to feature requests.

## Newly identified lineage / adoption record

- KUBYZ BREAKER — https://github.com/fortunto2/kubyz-breaker — downstream derivative of LOAF BREAKER, and thus in the wider CHOPPAH lineage. The creator describes its fork relationship directly. Firmware Hub lists v1.0.3 and 3 hub installs in its indexed snapshot. This is one independent derivative project, not evidence of three unique people or three active users. First added to this tracker 2026-12-12; project release date 2026-11-30.

## Daily source notes

- GitHub repository commit search checked the original plus Dembow, LOAF, NyxOverBreaker, SMK37 Pro and KUBYZ BREAKER. The original had active commits in the window; derivative repositories showed no commits in the 24h window in the returned recent-commit pages. Commit search is bounded by the connector's returned top 10 per repository and is not a full audit of all branches or PR discussions.
- Public web search covered GitHub, Reddit, YouTube, indexed Instagram queries, firmware catalogues and general FM-1 community pages. Search engines do not expose a complete feed; zero found is not proof of zero activity.
- Catalogue snapshot metrics: The Firmware Hub lists CHOPPAH 1.6 with 1,394 installs and 28 GitHub stars; LOAF BREAKER 0.9.130 with 1,234 installs and 16 stars; KUBYZ BREAKER 1.0.3 with 3 installs. Counts are provider-reported snapshots, not unique devices or people. Sources: https://thefirmwarehub.com/firmware/choppah/ ; https://thefirmwarehub.com/firmware/loafbreaker/ ; https://thefirmwarehub.com/firmware/kubyzbreaker/ .


## Daily source notes — 2026-12-13

- **Window checked:** 2026-12-12 08:07 to 2026-12-13 08:07 Europe/Amsterdam.
- **Result:** 0 confirmed new independent CHOPPAH-specific mentions; 0 new feature requests; 0 previously tracked CHOPPAH records with confirmed new activity. Cumulative lower bounds remain ≥7 mention records and ≥8 distinct requests; historical completeness remains incomplete.
- **Coverage:** 7 source/platform categories queried: Reddit (including r/MVaveFM1), YouTube, publicly indexed Instagram, GitHub, firmware catalogues/indexes, forums, and broader public web. Search engines and public indexing are incomplete.
- **Excluded as non-CHOPPAH-specific:** Reddit threads about a proposed FM-1 hardware mod and praise for Dark-1. They discuss the wider FM-1 ecosystem but do not credibly mention CHOPPAH or its derivatives. The mod thread had a new comment on 2026-12-13 asking for more knobs; this is not a CHOPPAH feature request.
- **Catalogue/derivative observation, not counted as independent community mention:** LOAF BREAKER 0.9.130 remains listed and explicitly credits CHOPPAH as its base. The version history shows its latest release dated 2026-12-10, outside this window; fresh indexing/crawling on 13 December is not new creator activity. Sources: https://thefirmwarehub.com/firmware/loafbreaker/ and https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker.
- **Other catalogue observation:** Amenity's indexed entry documents MIDI clock and Bluetooth MIDI improvements, but its latest listed release is 2.1.1 dated 2026-11-15. It is related FM-1 ecosystem context, not a CHOPPAH mention or a new request. Source: https://altstrument.org/firmware/m-vave-fm-1/amenity.
- **Instagram limitation:** only publicly accessible/indexed content can be searched; private accounts, Stories, unindexed Reels and many comments are not covered. YouTube comment indexing is similarly incomplete.


## Daily source notes — 2026-12-14

- **Window checked:** 2026-12-12 08:49 to 2026-12-13 08:49 Europe/Amsterdam.
- **Result:** 0 newly verified independent CHOPPAH-specific public mention records; 0 new feature requests; 0 previously tracked independent mention records with confirmed new activity. Cumulative lower bounds remain ≥7 mentions and ≥8 distinct feature requests; historical completeness remains incomplete.
- **Independent community coverage:** no qualifying new Reddit post/comment, YouTube video/comment, indexed Instagram item, forum post or creator post was verified in this window. Search coverage is not exhaustive; zero found is not proof of no activity.
- **Source families queried:** six: GitHub, firmware catalogues, Reddit, YouTube, public indexed Instagram, and forums/general web.
- **Original development (not independent adoption):** CHOPPAH merged USB MIDI host mode for two-device LINK in [PR #208](https://github.com/profikid/fm1-break-choppah/pull/208). It requires an externally powered USB-C host adapter/hub; a passive cable between stock FM-1 units is insufficient, and physical two-device acceptance remains open. PR #207 adds a separate complete V2 manual draft; it is not linked to the V1 manual and still identifies live pack loading during playback as not shipped. PR #198 adds chromatic keyboard mode to GLITCH. These are upstream product developments and are excluded from independent mentions and feature-request counts.
- **Related internal engineering:** public [Choppah-core PR #8](https://github.com/profikid/Choppah-core/pull/8), [#9](https://github.com/profikid/Choppah-core/pull/9), [#10](https://github.com/profikid/Choppah-core/pull/10), [#12](https://github.com/profikid/Choppah-core/pull/12), and [#13](https://github.com/profikid/Choppah-core/pull/13) document migration of the FM-1 product app into a modular Core, callback adapter integration, external sample-bank generation and build fixes. CI and host playback checks passed as described in those PRs; this is upstream/maintainer engineering, not external contributor activity or adoption. Sample-bank migration uses an external source directory; commercial and royalty-free WAV libraries are not copied into Core.
- **Other upstream integration:** [CHOPPAH Hub PR #178](https://github.com/profikid/choppah-hub/pull/178) preserves extended roll divisions in packs. Maintainer-owned work; not independent adoption.
- **No external contributors identified** in the returned 24-hour PR/issue sample. GitHub search result retrieval is capped by the connector result limits (up to 50 issues/PRs per query); it does not enumerate every commit, review comment, branch or contributor.
- **Metrics:** current repository search snapshot for the original returned 26 stars and 4 forks (retrieved 2026-12-13); no comparable verified watcher/download/install deltas for every derivative were available. Do not compare this GitHub snapshot directly with catalogue install counters.
- **Lineage:** KUBYZ BREAKER remains the only newly recorded lineage addition from the prior run; no new derivative was verified today. Existing direct fork records remain unqualified as active derivatives unless independent divergence/maintenance is evidenced.
- **Instagram limitation:** only publicly accessible/indexed content is searchable; private accounts, Stories, unindexed Reels and many comments are not covered. YouTube comments are not exhaustively retrievable.


### Catalogue metric refresh — 2026-12-13

- The current Firmware Hub CHOPPAH card shows **1,462 installs** and **30 GitHub stars** for CHOPPAH 1.6. Source: https://thefirmwarehub.com/firmware/choppah/ (retrieved 2026-12-13).
- The current LOAF BREAKER card shows **1,285 installs** and **17 GitHub stars** for 0.9.130. Source: https://thefirmwarehub.com/firmware/loafbreaker/ (retrieved 2026-12-13).
- The Hub home/index now shows **KUBYZ BREAKER 1.0.4** and **13 installs**; the individual detail card still surfaced 1.0.3 / 3 installs in another indexed snapshot. Treat this as an inconsistent/stale-index discrepancy, not a clean growth calculation. Sources: https://thefirmwarehub.com/ and https://thefirmwarehub.com/firmware/kubyzbreaker/ (retrieved 2026-12-13).
- GitHub repository search snapshot for the original returned **26 stars and 4 forks**, while the Firmware Hub card reports 30 stars. The sources disagree; preserve source-specific values and do not average them.
- These are cumulative snapshots, not previous-day deltas. The hub's own “this week” counters on its home page are not a 24-hour measure and are not attributed to unique people/devices.


## Daily source notes — 2026-12-14 (08:05 run)

- **Window checked:** 2026-12-13 08:05 to 2026-12-14 08:05 Europe/Amsterdam.
- **Independent community activity:** no new independent CHOPPAH-specific posts, videos or indexed creator posts verified. One previously discovered explicit request (TRS MIDI OUT) is retained as a new comment on an old Reddit thread, first seen in the preceding test audit; do not count it as a new post. Because the comment permalink was not recoverable, the thread URL is retained as evidence.
- **Counters:** cumulative independent mention records ≥8 (previous lower bound ≥7 plus one separately identified new comment record); cumulative distinct feature requests ≥9 (previous ≥8 plus TRS MIDI OUT); new mentions in this exact window 0; new requests in this exact window 0; previously tracked records with new activity 0 found. Historical archive remains incomplete.
- **Source families searched:** six: GitHub, firmware catalogues (The Firmware Hub, Mutant, other indexed directories), Reddit, YouTube, public indexed Instagram, and forums/general web. Search/index coverage is incomplete.
- **Original CHOPPAH activity:** [PR #209](https://github.com/profikid/fm1-break-choppah/pull/209) merged 14 Dec 04:48 UTC, integrating the pinned Choppah SDK engine. Its CI reports browser pack-builder, engine, layer, UX, Node, firmware and emulator checks passing; image 556,128 B (32 B smaller than baseline), RAM figures unchanged. Physical FM-1 acceptance remains outstanding; this is maintainer engineering, not external adoption.
- **Original CHOPPAH PRs opened during the window:** [#213](https://github.com/profikid/fm1-break-choppah/pull/213) adds computer-key labels and screen/keyboard/FM-1 focused emulator views plus iframe embed mode; [#214](https://github.com/profikid/fm1-break-choppah/pull/214) adds a blue/amber DUB-pad echo trail. Both are authored by the upstream maintainer, still open, and CI/browser verification is pending. Excluded from independent mention/adoption counts.
- **Build/Hub pipeline:** [#212](https://github.com/profikid/fm1-break-choppah/pull/212) fixes PR artifact packaging mismatch with the Hub receiver; merged 13 Dec, outside the new window. PRs #210/#211 also concern PR build artifacts and are maintainer work.
- **Derivative activity:** recent-commit searches (top 10 per repository) for Dembow, LOAF, NyxOverBreaker, SMK37 Pro and KUBYZ returned no commit timestamp in the exact 24h window. KUBYZ has earlier substantive 1.0.4 work (RING mode and look-ahead peak limiter) but not new work in this window. This does not rule out issue comments, private work or other branches.
- **Catalogue snapshot retrieved 14 Dec:** The Firmware Hub CHOPPAH 1.6 card: 1,509 installs and 32 GitHub stars; LOAF BREAKER 0.9.130 card: 1,342 installs and 17 stars. Hub home page separately showed LOAF 1,325 installs and 336 this week; card/home discrepancy is preserved. Sources: https://thefirmwarehub.com/firmware/choppah/ ; https://thefirmwarehub.com/firmware/loafbreaker/ ; https://thefirmwarehub.com/ .
- **Cross-catalogue snapshot:** FW Radar lists CHOPPAH 1.6 with 2,480 GitHub release downloads and 26 stars; Mutant lists CHOPPAH 1.6 and Dembow v0.2. These counters have different definitions and must not be added to Hub installs or treated as unique people. Source: https://fwradar.com/p/m-vave-fm-1/custom-firmware and https://mutant.cloud/stock .
- **No new derivative lineage verified.** KUBYZ BREAKER remains downstream of LOAF; CHOPPAH BOY remains affiliated and excluded from independent adoption. Direct forks remain unqualified as active derivatives absent meaningful independent divergence.
- **Coverage limits:** GitHub recent-commit result capped at 10 per repository; PR search sample bounded (30 for original query). No complete watcher/contributor/download inventory for every project. Instagram only public indexed content; YouTube comments and private/unindexed social content are not exhaustively retrievable.

## Feature-request implementation audit — current source vs shipped firmware (14 Dec 2026)

**Baseline:** latest public CHOPPAH release is 1.6 (23 Nov 2026); current main describes a 1.9 development snapshot. The 2.0 release checklist explicitly says main is not a release candidate and physical FM-1 acceptance is outstanding. Do not equate development source/host tests with shipped or hardware-validated behaviour.

| ID | Normalized request | Provenance / type | Development implementation | Shipped implementation/version | Evidence / remaining gap |
|---|---|---|---|---|---|
| F-001 | Add TRS MIDI clock input | Explicit; Reddit r/MVaveFM1; historical | **Complete** — current manual documents CLOCK IN FOLLOW from USB, TRS jack or Bluetooth | **Complete — 1.3** (clock-in support documented in MIDI/clock map; TRS is input-only) | https://github.com/profikid/fm1-break-choppah/blob/main/app/docs/MANUAL.md#global and https://altstrument.org/firmware/m-vave-fm-1/choppah |
| F-002 | Add 3/16 slice-loop length | Explicit; Reddit r/MVaveFM1; historical | **Complete** | **Complete — 1.3.1** | Release history and manual list 3/16 and 3/8 lengths: https://altstrument.org/firmware/m-vave-fm-1/choppah |
| F-003 | Add a sub / hoover / Reese bassline creator | Explicit; Reddit r/MVaveFM1; historical | **Not implemented** — current manual/README say sample-only; no synthesized bass engine | **Not implemented** | README: https://github.com/profikid/fm1-break-choppah ; manual says CHOPPAH does not synthesize bass or synth voices. |
| F-004 | Add LOAF-style build/drop transitions | Explicit; Reddit r/MVaveFM1; historical | **Partially implemented** — current loop/sequence and drop controls provide adjacent performance behaviour, but no verified equivalent of the requested dedicated build/drop workflow | **Partially implemented — 1.6** | Manual documents loop drop/restart and generator controls; not the complete requested LOAF-style transition workflow: https://github.com/profikid/fm1-break-choppah/blob/main/app/docs/MANUAL.md |
| F-005 | Add MIDI OUT through the FM-1 TRS jack | Explicit; Reddit comment on old thread; one independently identified comment | **Not implemented / hardware constrained** — manual explicitly says FM-1 has no MIDI OUT jack; TRS is input-only | **Not implemented** | CHOPPAH does send MIDI OUT over USB and Bluetooth (1.3), but that is not TRS output. Do not conflate general MIDI OUT with TRS MIDI OUT: https://github.com/profikid/fm1-break-choppah/blob/main/app/docs/MANUAL.md#global |

- **Important correction to the earlier test audit:** F-001 should be Complete, not Partial. The current manual explicitly states that CLOCK IN FOLLOW accepts MIDI clock from the TRS jack, and the released firmware history documents clock-in support. TRS is input-only, but that does not prevent receiving clock.
- **Separate distinction:** MIDI OUT over USB/Bluetooth is shipped from 1.3. The FM-1's TRS jack is input-only, so the new TRS MIDI OUT request remains not implemented and appears hardware-constrained. Do not mark the broader MIDI OUT capability absent.
- The four or more unrecoverable historical request items in the ≥8 baseline remain unitemized and **Unverified** until their source wording is recovered. Do not invent names or statuses.
- Status vocabulary: Complete, Partially implemented, Not implemented, Unverified. “Development” means current source/automated evidence; “Shipped” means publicly released installable firmware. Physical hardware acceptance is a separate gate.


## Daily source notes — 2026-12-14 (08:08 run)

- **Window checked:** 2026-12-13 08:08 to 2026-12-14 08:08 Europe/Amsterdam.
- **New independent mention:** M-004 — a Reddit commenter in r/MVaveFM1 explicitly said they were currently running Choppah on one of two FM-1 units while making ambient break beats. This is a new comment on a newly published hardware-rack thread, not a CHOPPAH release post. First seen/latest activity: 2026-12-13. Source thread: https://www.reddit.com/r/MVaveFM1/comments/1yjuegk/dramatic_lighting/ (the comment links back to https://www.reddit.com/r/MVaveFM1/comments/1yjjh0x/2x_fm1_powered_rack/). Sentiment positive/enthusiastic; type: community discussion / usage report. Count one unique comment-level mention, not every reply in the thread.
- **Counters:** cumulative independent mention records ≥9 (prior recoverable lower bound ≥8 plus M-004); distinct feature requests ≥9 (unchanged); new unique mentions this window 1; new feature requests 0; previously tracked records with new activity 0 confirmed. Historical totals remain incomplete; the ≥ values are lower bounds.
- **Feature request check:** the comment reports current use and describes a creative setup; it does not ask for a new capability. No new request added.
- **Source families queried:** Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, GitHub, firmware catalogues, forums and broader public web (7 categories). Search engine/index coverage is not exhaustive.
- **Catalogue/derivative context only:** CHOPPAH 1.6 remains the latest listed original release (23 Nov 2026); the Firmware Hub card snapshot shows 1,509 installs and 32 GitHub stars. LOAF BREAKER remains listed at 0.9.130 (last update 10 Dec). Amenity's latest listed version remains 2.1.1 (15 Nov). These are catalogue snapshots, not new independent community mentions or verified 24-hour deltas. Sources: https://thefirmwarehub.com/firmware/choppah/ ; https://fm1-editor.com/firmware/ ; https://altstrument.org/firmware/m-vave-fm-1/amenity ; https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker.
- **Other indexed ecosystem activity:** FW Radar's 14 Dec crawl lists LOAF BREAKER 0.9.130 and other new FM-1 projects; catalogue crawl timestamps do not establish that the creators published those items within this 24-hour window. Source: https://fwradar.com/p/m-vave-fm-1/custom-firmware.
- **Instagram limitation:** only public indexed posts/Reels/hashtags/creator accounts are searchable; private accounts, Stories, unindexed posts and many comments are not covered. YouTube comment indexing is incomplete.


## Daily source notes — 2026-12-15

- **Window checked:** 2026-12-14 08:20 to 2026-12-15 08:20 Europe/Amsterdam.
- **Independent community activity:** no new independent CHOPPAH-specific post, comment, video or indexed creator post was verified in this window. No new feature requests. Previously tracked records with new activity: 0 confirmed. Cumulative baseline remains **at least 9 unique independent mention records and at least 9 distinct feature requests**, incomplete lower bounds. The known new TRS MIDI OUT comment remains a comment-level mention on an older Reddit thread, not a new post.
- **Original CHOPPAH development (maintainer work; excluded from independent adoption):**
  - [PR #242](https://github.com/profikid/fm1-break-choppah/pull/242) merged 15 Dec 06:09 UTC: Stretcher FX expanded from 2x–8x to continuous 2.0x–32.0x in 0.1x steps, with waveform/grain animation and legacy setting migration. Automated firmware/engine/host/emulator checks and AMEN/THINK before-after captures passed. Physical FM-1 listening and high-ratio callback-load validation remain required.
  - [PR #239](https://github.com/profikid/fm1-break-choppah/pull/239) merged 15 Dec 02:10 UTC: adds pitch-preserving STRETCH as a mode of the existing HALF SPEED effect pad (HALF → DOUBLE → STRETCH), not a new pad or global setting. This directly reflects a user-requested workflow, not an independently sourced community feature request.
  - [PR #240](https://github.com/profikid/fm1-break-choppah/pull/240) merged 15 Dec 04:09 UTC: fixes 8-byte SDK context alignment that caused a startup crash on a physical FM-1. The exact fixed commit was flashed and started; the package built from that exact commit was not itself flashed.
  - [PR #241](https://github.com/profikid/fm1-break-choppah/pull/241) merged 15 Dec 05:19 UTC: EDIT white keys follow session zoom, with slice add/remove/pick and held-loop behaviour; host scenarios passed, physical LED/audio validation outstanding.
  - [PR #244](https://github.com/profikid/fm1-break-choppah/pull/244) opened 15 Dec 07:06 UTC: EDIT ORDER traverses all 128 bars; held white key acts as a temporary nudge/loop. Simulator tests reported; physical FM-1 listening not done.
  - [PR #243](https://github.com/profikid/fm1-break-choppah/pull/243) opened as draft 15 Dec 06:40 UTC: companion fix for live white-key LENGTH/PITCH/START/MODE edits and Stretcher regressions. Requires CI and physical FM-1 testing. Its explicit regression checks cover holding a white slice while changing LENGTH and retaining the selected stretch ratio after releasing HALF SPEED.
  - [PR #237](https://github.com/profikid/fm1-break-choppah/pull/237) merged 15 Dec 00:10 UTC: halves render scratch buffers, expected 3,072 B RAM saving; target memory and audio validation stated as required.
- **Feature implementation audit update:** the pitch-preserving HALF SPEED/STRETCH feature is **Development: Complete** (PRs #239/#242 and SDK PRs linked therein); **Shipped: Not implemented in public 1.6** because no new tagged public release was found. Physical high-ratio acceptance remains outstanding. This is recorded as a maintainer/user-directed feature, not added to the independent community request total. PR #243 is an open regression fix; do not treat it as shipped or fully validated.
- **LOAF BREAKER:** The Firmware Hub now lists **0.9.132 beta**, released 14 Dec, 607 KB, and 1,387 installs on its detail page. The home/index snapshot showed 1,373 installs and 322 this week; inconsistent counters are preserved rather than reconciled. The 0.9.132 release is dated 14 Dec but the listing does not expose a precise release time, so it cannot be confidently assigned to this exact 24-hour window. Sources: https://thefirmwarehub.com/firmware/loafbreaker/ and https://thefirmwarehub.com/.
- **CHOPPAH catalogue snapshot:** Firmware Hub shows CHOPPAH 1.6, 1,580 installs and 32 GitHub stars (retrieved 15 Dec). The version remains 1.6, released 23 Nov. This is a cumulative catalogue snapshot, not a 24-hour install delta or unique-user count. Source: https://thefirmwarehub.com/firmware/choppah/.
- **GitHub-derived project metrics (Altstrument snapshot, 15 Dec):** CHOPPAH 32 stars, 7 forks (2 marked active), 1 watcher, 4 contributors; 1,336 commits in the past year; 45 closed / 6 open issues; 165 of 184 PRs merged. These are provider-derived snapshot metrics and not necessarily identical to GitHub live counts. Source: https://altstrument.org/firmware/m-vave-fm-1/choppah. The 4 contributors are repository-wide, not four new contributors in this reporting window. No external contributor activity was identified in the checked recent PR sample.
- **Newly surfaced adjacent FM-1 project, not CHOPPAH lineage:** [De-Pattern / Ravel_FM1](https://github.com/De-Pattern/Ravel_FM1) is described in the M-VAVE FM-1 GitHub topic index as an eight-track groovebox with synth, struck and drum-machine tracks; indexed as updated 14 Dec. It is an independent FM-1 firmware project, not a CHOPPAH derivative based on evidence retrieved, and is not included in CHOPPAH lineage/adoption totals. Source: https://github.com/topics/m-vave.
- **Other adjacent project:** FartyPants/fm1-nachtfahrt remains an FM-1 generative instrument, last indexed update 15 Nov; unrelated to CHOPPAH lineage. Source: https://github.com/topics/m-vave.
- **Project lineage:** no new CHOPPAH-derived fork/port/descendant verified in this window. Dembow, LOAF, NyxOverBreaker, SMK37 Pro, KUBYZ and affiliated CHOPPAH BOY retain their prior classifications. CHOPPAH BOY remains excluded from independent adoption totals.
- **Coverage:** six source families queried: GitHub (repositories/PRs/issues/topics), firmware catalogues (The Firmware Hub, Mutant/other indexes), Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, forums/general web. GitHub PR search for the original returned a bounded recent sample (30 results); derivative PR searches and public search indexes are not exhaustive. Public commit histories, full contributor histories, watchers and downloads for every derivative were not completely retrievable. Instagram only covers public indexed posts/Reels/accounts; private content, Stories and unindexed Reels/comments are not covered. YouTube comments are not exhaustively indexed. A zero result is not proof of no activity.
