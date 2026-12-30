# CHOPPAH ecosystem cumulative tracker

**Tracker baseline refreshed:** 2026-12-17 08:09 Europe/Amsterdam  
**Window checked:** 2026-12-11 08:42 to 2026-12-12 08:42 Europe/Amsterdam  
**Historical completeness:** incomplete. Recoverable prior reports establish lower bounds, not a complete event archive. Never interpret these as total internet-wide counts.

## Cumulative counters (minimums)

| Measure | Count | Notes |
|---|---:|---|
| Independent public mention records | ≥13 | Updated through 2026-12-23; lower bound because older source-by-source history is incomplete. |
| Distinct feature requests | ≥10 | Updated through 2026-12-23; at least four historical requests remain unitemized. |
| New independent mentions in latest 24h window | 1 | One new meaningful comment on the existing KRATER-KAT release thread, 2026-12-22; exact time unavailable. |
| New feature requests in latest 24h window | 1 | Suggestion to add USB-stick storage or an SD-card modification for external sample storage, on KRATER-KAT release thread, 2026-12-22. |
| Previously seen records with new activity | 1 | Existing KRATER-KAT Reddit release thread received new comments, including an external-storage suggestion and a follow-up reaction on 2026-12-23. |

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


## Daily source notes — 2026-12-16

- **Window checked:** 2026-12-15 08:53 to 2026-12-16 08:53 Europe/Amsterdam.
- **Independent community activity:** no new CHOPPAH-specific independent post, comment, video or indexed creator post was verified in this window. No new feature requests and no previously tracked mention with confirmed new activity. Cumulative lower bounds remain **at least 9 unique independent mention records and at least 9 distinct feature requests**; historical archive remains incomplete.
- **Non-qualifying Reddit result:** a new r/MVaveFM1 post on 15 Dec discusses installing firmware through an iPad, RemoteFM1 and recovery from stock firmware problems: https://www.reddit.com/r/MVaveFM1/comments/1ylehfx/installing_firmware_via_ipad/ . It does not mention CHOPPAH or request a CHOPPAH capability, so it is not counted as a CHOPPAH mention or feature request. It is relevant general FM-1 installability context only.
- **Original CHOPPAH repository activity:** no new original-repository PR created/merged in the exact window was verified. PRs #240–#245 and the Stretcher/UI changes discussed in the 15 Dec report predate the 08:53 Amsterdam window boundary. In particular #243 merged at 07:51 UTC (08:51 Amsterdam), approximately two minutes before the window, and #244/#245 were earlier. Do not misattribute these to today's window.
- **SDK work during the window (maintainer/affiliated engineering, not external adoption):**
  - [SDK PR #179](https://github.com/profikid/choppah-sdk/pull/179) merged 15 Dec 11:42 UTC: adds a read-only .chpk pack reader to the SDK, with 66 test packs, malformed-file tests, and consistency checks against the Hub JS reader. First consumer identified is affiliated CHOPPAH Boy 3D. Live Hub pack/device testing remains outstanding.
  - [SDK PR #180](https://github.com/profikid/choppah-sdk/pull/180) merged 15 Dec 15:03 UTC: fixes silent gaps between white-key slices and corrects STRETCH ratio application; host tests reported 298/298. Physical FM-1 test not done; grain-rate robotic ring at high ratios (around 16x+) remains noted.
  - [SDK PR #181](https://github.com/profikid/choppah-sdk/pull/181) merged 15 Dec 15:47 UTC: adds configurable STRETCH ramp time in 16ths, with 302/302 engine checks. Not checked on FM-1.
  - [SDK PR #182](https://github.com/profikid/choppah-sdk/pull/182) merged 15 Dec 16:28 UTC: makes STRETCH a true slow-motion path at 1/ratio, synchronizing break, phrase, drum lanes and held-key repeats without changing transport tempo; 329/329 engine checks. Not checked on FM-1.
  - These SDK changes are authored by the project maintainer and are not external contributor activity or community feature requests. The pack reader is an affiliated ecosystem integration, not independent adoption.
- **Feature implementation audit update:** STRETCH 2x–32x remains **Development: Complete** in SDK and firmware source, including follow-up fixes for ratio, silence and held-key loop behaviour (SDK PRs #177–#182; firmware PR #242 and merged integration PR #243). **Shipped: Not implemented** in public CHOPPAH 1.6; no newer public original firmware release was verified. **Physical acceptance: Unverified/not complete**; SDK PR #182 explicitly says no FM-1 test, and high-ratio sound/CPU behaviour still needs device listening. Adjustable STRETCH ramp time is also development-only, not shipped.
- **Other implementation distinction:** CHOPPAH 1.6 remains the latest public original release (23 Nov 2026). Development changes merged to main or SDK do not change shipped status until included in a public installable release.
- **Catalogue snapshot retrieved 16 Dec:** The Firmware Hub CHOPPAH 1.6 card reports **1,659 installs and 32 GitHub stars**: https://thefirmwarehub.com/firmware/choppah/ . LOAF BREAKER 0.9.132 beta reports **1,387 installs and 19 GitHub stars**: https://thefirmwarehub.com/firmware/loafbreaker/ . LOAF 0.9.132 is listed as released 14 Dec. These are cumulative snapshots, not unique users or verified 24-hour install deltas.
- **Derivative activity:** GitHub PR search returned no updated PRs in LOAF BREAKER or Dembow for the queried window. This is a bounded repository PR search, not proof of no commits, private work or activity on other branches. NyxOverBreaker, SMK37 Pro and KUBYZ were not shown to have a new release in the exact window.
- **Lineage:** no new CHOPPAH-derived fork/port/descendant verified. De-Pattern/Ravel_FM1 remains adjacent FM-1 firmware, not a CHOPPAH descendant. CHOPPAH BOY remains affiliated and excluded from independent adoption totals.
- **Source families queried:** six: GitHub (original, SDK and derivative PR/issue searches), firmware catalogues (The Firmware Hub and indexed firmware directories), Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, and forums/general web. Search coverage is not exhaustive.
- **Retrieval limits:** GitHub PR searches were capped at 30 results for the original and 20 for SDK/derivative queries. Search engines do not provide complete social feeds. Instagram coverage is limited to public indexed content; private accounts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments are not exhaustively retrievable. Watcher/download metrics were not available uniformly across all projects. A zero result is not proof of zero activity.


## Daily source notes — 2026-12-17

- **Window checked:** 2026-12-16 08:09 to 2026-12-17 08:09 Europe/Amsterdam.
- **Counters:** cumulative lower bounds remain **≥9 independent mention records** and **≥9 distinct feature requests**. New original-CHOPPAH-specific independent mention records: **0 confirmed**. New feature requests: **0**. Repeat activity: **1 existing derivative/lineage record updated by a new LOAF BREAKER release**. Historical archive remains incomplete; the totals are lower bounds.
- **Derivative release activity:** The Firmware Hub lists **LOAF BREAKER 0.9.136 beta**, released 2026-12-16, with 1,495 hub installs and 20 GitHub stars in the retrieved snapshot. Its listing explicitly says it is based on CHOPPAH by Laurens Profittlich. This is a new release from an already tracked downstream project, not a new independent mention record or a new derivative. Source: https://thefirmwarehub.com/firmware/loafbreaker/ . The related Altstrument version history currently shows 0.9.132 dated 14 Dec, so catalogue/version-history indexing is inconsistent; use the Firmware Hub's specific 0.9.136 release entry as the evidence and retain the discrepancy.
- **Firmware directory refresh:** fm1-editor.com reports its latest directory update as 16 Dec 2026 and lists LOAF BREAKER 0.9.135 among new versions. This corroborates recent LOAF activity but conflicts with The Firmware Hub's 0.9.136 listing. It does not show a new CHOPPAH original release; CHOPPAH remains listed at 1.6. Source: https://fm1-editor.com/firmware/.
- **Reddit, 17 Dec leads outside/at the boundary:** M-Deck, an on-device firmware manager using an SD-card expansion and Wi-Fi, was surfaced as published 17 Dec: https://www.reddit.com/r/MVaveFM1/comments/1ymsyit/mdeck_ondevice_firmware_manager_sd_card/ . A new-owner advice thread also surfaced: https://www.reddit.com/r/MVaveFM1/comments/1ymr3je/just_to_get_my_brandnew_fm1_anyone_any_advice/ . Search results did not provide reliable publication times proving either fell within the 08:09 cutoff; neither surfaced a direct CHOPPAH reference. They are excluded from today's mention and request totals.
- **Other adjacent FM-1 development:** A USB-storage support / FLUTTER experimental four-deck tape-machine post was surfaced dated 16 Dec: https://www.reddit.com/r/MVaveFM1/comments/1ymcqv8/usb_storage_support_for_the_fm1/ . It describes WAV playback from USB storage. No direct CHOPPAH reference or desired CHOPPAH change was established; excluded from CHOPPAH mention and feature-request totals.
- **No new original CHOPPAH community post, independent review, demo, tutorial, creator video or direct CHOPPAH comment was confirmed in the exact window.** No new feature request was identified. The LOAF BREAKER release is repeat activity in the existing derivative record, not a fresh independent adoption event.
- **M-VAVE forum:** Current indexed forum overview includes FM-1 firmware discussions and an official flash compatibility notice, but the compatibility notice was originally published 10 Nov and is not new activity in this window. Sources: https://forum.m-vave.com/ and https://forum.m-vave.com/topic/89 .
- **Source families queried:** seven: Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, GitHub/public project repositories, firmware catalogues (The Firmware Hub and fm1-editor), M-VAVE official forum, and broader public web.
- **Coverage limits:** Search-engine and social indexing is incomplete. Reddit leads on 17 Dec lack reliable time-of-day data and were not forced into the prior-24-hour window. Instagram is limited to publicly accessible/indexed posts, Reels, hashtags and creator accounts; private accounts, Stories, unindexed content and many comments are not covered. YouTube comments are not exhaustively searchable. GitHub/catalogue metrics are snapshots, not unique people or device counts. No private Discord/Facebook coverage.


## Daily source notes — 2026-12-17 (08:48 run)

- **Window checked:** 2026-12-16 08:48 to 2026-12-17 08:48 Europe/Amsterdam.
- **Counters:** cumulative independent mention records remain **≥9**; cumulative distinct feature requests remain **≥9**. New CHOPPAH-specific independent mentions: **0 confirmed**. New feature requests: **0**. Repeat activity with new evidence: **1 existing derivative project (LOAF BREAKER) with further release/development activity**. Historical archive remains incomplete; all cumulative totals are lower bounds.
- **Original CHOPPAH development:** [PR #269](https://github.com/profikid/fm1-break-choppah/pull/269) merged 16 Dec 18:03 UTC. Its resulting commits establish SEQ as the session editor, with a SHOTS / LOOPS track; drum lanes are removed from that SEQ concept. Supporting commit: https://github.com/profikid/fm1-break-choppah/commit/897f77f72e51d9295cbf4d7c1cc5b043613a5c13 . Documentation/specification follow-up: https://github.com/profikid/fm1-break-choppah/commit/d568d4aab5e479ee712ceb1e8a815ee93f087c3d . This is significant upstream product development, not independent community adoption or a sourced community feature request.
- **Other upstream development:** [PR #266](https://github.com/profikid/fm1-break-choppah/pull/266) merged 16 Dec 10:28 UTC, adding CHOPPERS game/lives behaviour; its commit describes selectable lives (3, 5, 9, 15 or unlimited), score-based extra lives and progressive narrowing every 16 bars. [PR #268](https://github.com/profikid/fm1-break-choppah/pull/268) documents GLOBAL > SYSTEM K1 PITCH RANGE. These are maintainer work, excluded from independent mentions and community-request totals.
- **LOAF BREAKER development:** GitHub commit search (top 10 recent commits) found substantive 16 Dec activity. The creator updated the documented break library to 134 total breaks, 64 by FLEXOR, five built in, and refreshed the Hub card, README, site, VST, Studio, manual and library README: https://github.com/FLEXOR-R/loaf-breaker/commit/bba94f732870cb8ef33da2303076347fcf82d57e . Further commits automate sending a CUSTOM's memory breaks after installation: https://github.com/FLEXOR-R/loaf-breaker/commit/408d6c4b9fba5e7d7f725e44c3dc0509565d9b7a . This is continued activity in an existing derivative, not a new project or external contributor.
- **LOAF release version reconciliation:** The Firmware Hub currently lists **0.9.136 beta**, released 16 Dec, 607 KB, **1,495 installs** and **20 GitHub stars**: https://thefirmwarehub.com/firmware/loafbreaker/ . Reverbose currently lists **0.9.135**, 20 stars, 4 forks and 1,075 commits, last commit 16h ago: https://reverbose.com/f/loaf-breaker . Altstrument's version history remains at 0.9.132. Preserve these source-specific differences; do not silently harmonize stale indexes.
- **Original CHOPPAH catalogue snapshot:** The Firmware Hub currently reports **1,747 installs** for CHOPPAH 1.6 and 32 GitHub stars: https://thefirmwarehub.com/firmware/choppah/ . Reverbose independently reports 32 stars, 7 forks, 1,430 commits and a last commit 23 minutes before its crawl: https://reverbose.com/f/fm1-break-choppah?tab=releases . Altstrument's 15 Dec snapshot reports 32 stars, 7 forks (2 marked active), 1 watcher, 4 contributors, 1,336 commits in the past year, 45 closed / 6 open issues and 165/184 merged PRs: https://altstrument.org/firmware/m-vave-fm-1/choppah . These are dated provider snapshots with differing counting windows; not user counts. No reliable new external contributor attribution was established.
- **New wider FM-1 community signal, excluded from CHOPPAH totals:** Reddit post **M-Deck: On-Device Firmware Manager (SD Card)** appeared 17 Dec: https://www.reddit.com/r/MVaveFM1/comments/1ymsyit/mdeck_ondevice_firmware_manager_sd_card/ . Its creator describes an SD-card / m-card based, Wi-Fi firmware download, storage and standalone firmware-swapping workflow. Comments include positive interest and a report that m-cards have shipped. This is a new adjacent FM-1 tooling project and relevant distribution infrastructure, but the post does not mention CHOPPAH specifically and no CHOPPAH integration was demonstrated; do not count it as a CHOPPAH mention, derivative or feature request. Exact post time is not exposed in the retrieved snippet, so it is only a date-level lead around the reporting boundary.
- **Project lineage / activity check:** Recent-commit searches (top 10 per repository) for Dembow, NyxOverBreaker, SMK37 Pro and KUBYZ returned no commit timestamp within the checked 24h window. LOAF had the above commits. CHOPPAH original had multiple commits and merged PRs. No new descendant or port was verified. CHOPPAH BOY remains affiliated and excluded from independent adoption.
- **Source families queried:** seven: GitHub (original and SDK plus six derivative repositories), The Firmware Hub, Reverbose/Altstrument/firmware directories, Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, M-VAVE forum and broader public web. Exact accessible platform coverage varied by source.
- **Retrieval limits:** GitHub recent-commit searches were capped at 10 per repository; web search results were bounded and did not expose complete feeds. Instagram is limited to publicly indexed content; private accounts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments are not exhaustively searchable. Reddit timestamps were sometimes date-only. No private Discord/Facebook coverage. Zero results do not prove zero activity.
- **Feature implementation audit:** no new independent community request was found. Existing request statuses carry forward. Do not mark the new SEQ/SHOTS/LOOPS or CHOPPERS game features as community-request implementations; they are upstream product work unless a separately sourced community request is found. The prior STRETCH audit remains: development complete in source/SDK, not shipped in public CHOPPAH 1.6, physical FM-1 acceptance unverified.


## Daily source notes — 2026-12-18

- **Window checked:** 2026-12-17 08:44 to 2026-12-18 08:44 Europe/Amsterdam.
- **Cumulative totals:** retain the incomplete historical lower bounds of ≥9 independent mentions and ≥9 distinct feature requests. Do not treat these as complete internet-wide totals. No new independent CHOPPAH-specific mention or feature request was verified in this window. No confirmed new activity on previously tracked CHOPPAH community records.
- **Original CHOPPAH upstream development (maintainer-owned; excluded from independent adoption):** [PR #275](https://github.com/profikid/fm1-break-choppah/pull/275) merged 2026-12-18 06:28 UTC. Adds persistent GLOBAL → SYSTEM Debug Mode and compact live header telemetry for CPU load, boot peak, audio underruns (XRUNs), and overload-shed FX slot; BPM remains visible. UI-loop refresh is 10 Hz; no audio-callback instrumentation/allocation; uses reserved settings byte for save-layout compatibility. PR description says CI build/test results pending and physical load-test acceptance required. Related commits: [9ae067a](https://github.com/profikid/fm1-break-choppah/commit/9ae067a8eda09c09d345bc44e6e74c810e1bf737), [729bbb9](https://github.com/profikid/fm1-break-choppah/commit/729bbb902479c444b977af9163c36c60141666ef), [27ade9b](https://github.com/profikid/fm1-break-choppah/commit/27ade9b3dce48702043e3c7cd01ff0515ad46c00). Another commit labels audio-render load accurately.
- **SDK engineering (maintainer-owned; excluded from independent adoption):** [PR #185](https://github.com/profikid/choppah-sdk/pull/185) merged 2026-12-17 14:03 UTC, skipping bass DSP while the voice is idle. [PR #184](https://github.com/profikid/choppah-sdk/pull/184) removes libm dependency from bass MIDI-frequency calculation. These are resource/CPU improvements, not community feature requests.
- **LOAF BREAKER:** public GitHub commit search returned three meaningful BREAKS-page commits on 2026-12-17, including [fe02399](https://github.com/FLEXOR-R/loaf-breaker/commit/fe023996357f02e42a239c0057d2e07d515739e5), which reads each CUSTOM FM-1's firmware and memory break lists and displays them on the other machine's link, and [1ef9626](https://github.com/FLEXOR-R/loaf-breaker/commit/1ef9626db863b3175c2720ea0cc8f4e7c413f773), which exposes the other CUSTOM device's lists in the browser. This is creator/project activity, not an external CHOPPAH feature request.
- **Derivative repo checks:** no commits returned since the cutoff for Dembow, NyxOverBreaker, SMK37 Pro, or affiliated CHOPPAH BOY. This is a bounded GitHub API result, not proof of no activity elsewhere.
- **Repository snapshot:** CHOPPAH GitHub API PR payload showed 32 stars, 8 forks, 6 open issues; watcher field in API payload equals stars and is not a distinct watcher count. Prior 15 Dec snapshot had 7 forks, so record 8 as current 18 Dec snapshot, not adoption. No new external contributor established.
- **Catalogue snapshot (18 Dec):** Firmware Hub lists CHOPPAH 1.6 with 1,816 installs and 32 GitHub stars; LOAF BREAKER 0.9.136 with 1,552 installs and 20 stars. The hub's indexed homepage separately showed 1,782 CHOPPAH installs and 1,521 LOAF installs, illustrating crawl/cache disagreement. Treat as provider snapshots, not unique devices or exact daily deltas. Sources: https://thefirmwarehub.com/firmware/choppah/ and https://thefirmwarehub.com/firmware/loafbreaker/ .
- **Wider FM-1 ecosystem discovery:** FW Radar's 18 Dec index lists new/updated projects including Jangada (Felucca fork), Melodee, Felucca [Salt], fm1-lofi, Amenity, and other firmware. These are adjacent FM-1 projects; no CHOPPAH lineage evidence, so they are not added to independent CHOPPAH derivative totals. Source: https://fwradar.com/p/m-vave-fm-1/custom-firmware .
- **External community:** no qualifying new CHOPPAH-specific Reddit, YouTube, indexed Instagram or forum mention verified. The older Reddit CHOPPAH announcement remains a historical record, not a new post/comment in this window: https://www.reddit.com/r/MVaveFM1/comments/1xk6sm2/choppah_a_free_amen_break_chopper_firmware_for/ .
- **Coverage and limits:** searched 7 source families: GitHub, Firmware Hub, Mutant, other firmware indexes (FW Radar/Rackears/Les), Reddit, YouTube, public indexed Instagram, and general web/forum indexes. GitHub API commit requests were bounded to 30 original, 20 SDK/LOAF, and 10 per derivative repo; PR list bounded to 15 recently updated entries. Instagram is public/indexed only; private posts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments and forum archives are not exhaustively indexed. Zero results are not proof of zero activity.


## Daily source notes — 2026-12-18 (08:50 run)

- **Window checked:** 2026-12-17 08:50 to 2026-12-18 08:50 Europe/Amsterdam.
- **Counters:** cumulative lower bounds increase to **≥10 independent public mention records** and remain **≥9 distinct feature requests**. One new independent media article explicitly names CHOPPAH as the foundation of LOAF BREAKER. New feature requests: **0**. Repeat activity: existing LOAF BREAKER lineage continues to receive coverage, but the article itself is a distinct newly published media record.
- **New independent media mention M-005:** Dan Zai Music, “FM-1 firmware updates: ChoralRoot, LOAF BREAKER, Ravel (Frodhes),” published 2026-12-17 (search result says yesterday). It explicitly identifies LOAF BREAKER as built on CHOPPAH and describes its development/recent releases. This is a new editorial/media mention, not a new user adoption or derivative. Source: https://danzaimusic.com/news/fm1-firmware-updates-choralroot-loaf-breaker-ravel-frodhes/ .
- **LOAF BREAKER version context:** article discusses the 0.9.131–0.9.136 release sequence, with 0.9.136 dated 2026-12-16. The Firmware Hub currently lists 0.9.136 beta, released 16 Dec, and explicitly credits CHOPPAH: https://thefirmwarehub.com/firmware/loafbreaker/ . Altstrument's version history remains stale at 0.9.135/0.9.132 depending on page snapshot: https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker . Preserve source discrepancy; do not harmonize versions without evidence.
- **Other indexed ecosystem references:** FW Radar's 18 Dec index describes CHOPPAH 1.6 and reports 26 stars / 2.4k release downloads; these are catalogue metrics, not unique people and not new independent mentions. Source: https://fwradar.com/p/m-vave-fm-1/custom-firmware . fm1-editor's directory crawl reports LOAF BREAKER 0.9.136 and an updated directory, but directory refresh alone is not an independent community mention: https://fm1-editor.com/firmware/ .
- **No new CHOPPAH-specific Reddit, YouTube video/comment, publicly indexed Instagram post, or forum discussion was verified in this window.** No new feature request was identified. The known request tracker remains incomplete; retain the ≥9 lower bound and existing per-request statuses. Do not treat editorial description of existing features as requests.
- **Source families searched:** seven: Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, GitHub/public repositories, firmware catalogues (The Firmware Hub, FW Radar, fm1-editor, Altstrument), M-VAVE/forum and broader public web/media search.
- **Coverage limits:** search engines do not expose complete feeds. Instagram coverage is restricted to public/indexed posts, Reels, hashtags and creator accounts; private accounts, Stories, unindexed content and many comments are inaccessible. YouTube comments are not exhaustively searchable. Some Reddit results expose dates without exact times. GitHub and catalogue counters are provider snapshots, not unique user counts. No private Discord/Facebook coverage. Zero results are not proof of zero activity.


## Daily source notes — 2026-12-19

- **Window checked:** 2026-12-18 08:17 to 2026-12-19 08:17 Europe/Amsterdam.
- **Counters:** carry forward the latest recoverable report baseline of **≥10 independent public mention records** and **≥9 distinct feature requests**. These remain incomplete historical lower bounds. **New CHOPPAH-specific independent mentions: 0 confirmed. New feature requests: 0. Repeat activity with new activity: 0 confirmed.** Do not count wider FM-1 posts as CHOPPAH mentions unless they explicitly identify CHOPPAH or a verified descendant.
- **New wider FM-1 creator post, excluded from CHOPPAH totals:** Reddit user u/Still_North_9969 posted “What I’ve made so far…” in r/MVaveFM1 on 2026-12-18. It presents five generative/ambient firmware projects: The Outside Inside, After Images, Expectation Reality, Bubble Gardens and Wavers. The creator says these began from a Tessera fork, are playable in a browser, and were tested on both old and new FM-1 chip versions. One positive comment was visible. This is a new adjacent FM-1 creator/project record, not a CHOPPAH mention, derivative, or feature request. Source: https://www.reddit.com/r/MVaveFM1/comments/1yo5b0l/what_ive_made_so_far/ . Creator links: https://thegrizard.github.io/The-Outside-Inside/ ; https://thegrizard.github.io/After-Images/ ; https://thegrizard.github.io/Expectation-Reality/ ; https://thegrizard.github.io/Bubble-Gardens/ ; https://thegrizard.github.io/Wavers/ . First seen 2026-12-19 report; latest activity 2026-12-19 crawl. Sentiment positive; type independent adjacent firmware showcase. Excluded from independent CHOPPAH mention totals because CHOPPAH is not named.
- **Firmware directory refresh:** fm1-editor.com reports its directory updated 2026-12-19, adding mellodron 1.0.1. It lists 676 firmware projects overall; CHOPPAH remains 1.6, updated 23 Nov 2026, 32 GitHub stars; LOAF BREAKER remains 0.9.136, updated 16 Dec 2026, 20 stars. The directory refresh is not new CHOPPAH project activity. Source: https://fm1-editor.com/firmware/ .
- **Lineage evidence:** the directory explicitly describes LOAF BREAKER as built on CHOPPAH and KUBYZ BREAKER as a fork of LOAF BREAKER. KUBYZ remains downstream; no new lineage project verified. Sources: https://fm1-editor.com/firmware/ and https://github.com/FLEXOR-R/loaf-breaker/ .
- **Original repository snapshot discrepancy:** GitHub's public repository page currently shows 26 stars, 4 forks and 784 commits, while fm1-editor's directory lists 32 stars. Preserve source-specific snapshots; do not reconcile or infer unique users. GitHub page: https://github.com/profikid/fm1-break-choppah . Directory: https://fm1-editor.com/firmware/ .
- **Original firmware development state:** the repository README now describes a **1.9 development snapshot**, not a new public release. It describes sample-first break performance, split-break, loops/one-shots, EDIT/session-editor work, six-engine mono bass instrument direction and pack v2; it also explicitly says physical FM-1 CPU, timing, flash-write and long-soak acceptance is still required. CHOPPAH 1.6 remains the directory-listed public release, dated 23 Nov 2026. Do not mark 1.9 as shipped. Source: https://github.com/profikid/fm1-break-choppah .
- **No new derivative releases or verified commits found** for Dembow, LOAF BREAKER, NyxOverBreaker, SMK37 Pro or KUBYZ within the exact 24-hour window. The directory still lists LOAF 0.9.136 (16 Dec) and KUBYZ 1.0.4 (1 Dec). This is a bounded public-index/repository check, not proof of no branch, issue-comment or private development.
- **External contributors:** no new external contributor attribution verified in this window. Current repo star/fork snapshots vary across providers; stars/forks are not contributors or users. No uniformly comparable watcher, download or per-derivative install metrics were retrieved today.
- **Feature-request audit:** no new independent request identified. Preserve prior statuses: TRS MIDI clock input Complete / shipped 1.3; 3/16 slice-loop Complete / shipped 1.3.1; bassline creator Not implemented; LOAF-style build/drop transitions Partially implemented / partially shipped 1.6; TRS MIDI OUT Not implemented and hardware constrained. Historical unitemized request records remain Unverified. Development-source changes are not shipped until included in a public installable release and physical acceptance remains a separate gate.
- **Source families queried:** seven: GitHub/public repositories, fm1-editor firmware directory, Firmware Hub/indexed catalogue references, Reddit/r/MVaveFM1, YouTube search, public indexed Instagram search, and forums/general public web. The Reddit post above is an adjacent-community lead only.
- **Retrieval limits:** public web search result sets are bounded; repository pages expose only snapshots and do not enumerate all branches, comments or watchers. GitHub star counts conflict by provider. fm1-editor lists 676 firmwares, but this is catalogue breadth, not 676 active projects or users. Instagram is limited to publicly indexed content; private accounts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments are not exhaustively searchable. No private Discord/Facebook coverage. Zero results do not prove zero activity.


## Daily watch — 19 December 2026

Reporting window: 18 Dec 08:51–19 Dec 08:51 CET.

### New independent mention
- **M-011 — YouTube Short:** Thiago Adamo / Game Audio Academy, “FM-1 CHOPPAH: The AMEN BREAK firmware #shorts”, published 17 Dec 2026. Positive creator coverage; says CHOPPAH made him buy his third FM-1 and points viewers to @DECIMA1. Link: https://www.youtube.com/watch?v=k6hyQFhax6E
- Counted as one new unique media mention. The 18 Dec Reddit comment below is activity on an existing Reddit discussion, not a new mention record.

### Repeat activity / feature-request evidence
- **Existing MIDI clock stability request gained new activity on 18 Dec 2026.** A participant in the original CHOPPAH Reddit thread reported that CHOPPAH drifts off beat when synced with another FM-1 and an Arturia Keystep over TRS MIDI, requiring the clock to be restarted every 5–10 minutes. Link: https://www.reddit.com/r/MVaveFM1/comments/1xk6sm2/choppah_a_free_amen_break_chopper_firmware_for/
- This is repeat evidence for the existing external MIDI clock stability concern, not a new independent feature request. The earlier comment (25 Nov) suggested a BPM override in EXT mode as a possible remedy. Preserve that as the user's proposed solution, not as a confirmed implementation requirement.
- A separate 12 Dec comment in the same thread asks why MIDI OUT is not available through TRS. Keep distinct from MIDI clock input/stability.

### Excluded / wider ecosystem
- The two-FM-1 synchronization question (https://www.reddit.com/r/MVaveFM1/comments/1y8l2am/how_to_connect_3_fm1_to_sync_play/) is older than this reporting window and does not directly request a CHOPPAH change.
- Current firmware catalogue indexing and derivative activity are not counted as independent CHOPPAH mentions unless a new authored source explicitly discusses CHOPPAH.

### Coverage and limitations
- Search covered Reddit, YouTube, publicly indexed Instagram, GitHub, firmware catalogues, forums, and broader public web.
- No qualifying Instagram post or other new platform-specific CHOPPAH record was confirmed. Instagram coverage is limited to publicly accessible/indexed content and is not exhaustive. YouTube comment indexing is incomplete.
- Cumulative counts remain lower bounds because older tracker history contains unitemized records.



## Daily source notes — 2026-12-20

- **Window checked:** 2026-12-19 08:24 to 2026-12-20 08:24 Europe/Amsterdam.
- **Cumulative lower bounds:** ≥11 independent public mention records; ≥9 distinct feature requests. Historical completeness remains incomplete; the older per-record archive is partial.
- **New independent CHOPPAH mention:** Reddit r/MVaveFM1 post by u/Still_North_9969, 2026-12-19: https://www.reddit.com/r/MVaveFM1/comments/1yoex53/i_wanted_an_sp404_in_my_pocket_so_i_made_this_for/ . Creator explicitly says they fell in love with CHOPPAH and built KRATER-KAT, a separate FM-1 live hip-hop sampling firmware. First/latest seen: 2026-12-19. Sentiment: positive/inspired; type: creator project showcase and independent derivative lead. Count one new public mention record, not one user/install. KRATER-KAT is work in progress, no public repository/release link found; country unknown. Do not count as a released installable derivative yet.
- **No new feature request** in that post: it invites general feedback and asks what features people would want, but does not state a specific desired capability. Do not convert generic invitation into a request.
- **Other adjacent creator post excluded:** Ear Olympics, https://www.reddit.com/r/MVaveFM1/comments/1yp2ean/update_i_turned_my_fm1_into_a_crazy_eartraining/ (20 Dec), showcases a custom FM-1 ear-training game collection but does not mention CHOPPAH or a CHOPPAH lineage relationship. Exclude from CHOPPAH mention/adoption totals.
- **Original development:** PR #279 merged 2026-12-19: https://github.com/profikid/fm1-break-choppah/pull/279 . Adds the SUBWAY bass editor and SDK bass integration: five sections (ENGINE/TONE/ENV/MOD/MIX), per-engine saved sound, scale/octave on white keys, legato glide, ADSR, tempo-synced wobble, sub octave; routes bass through mixer/master FX and supports ducking the break kick. This materially advances the previously tracked sub/hoover/Reese bassline-creator request in development. Status: partially implemented / merged in development; not publicly shipped (latest public firmware remains 1.6). Physical hardware validation not established by merge alone.
- **Original GitHub snapshot retrieved 2026-12-20:** 32 stars, 9 forks, 1 watcher (subscribers), 7 open issues; pushed 2026-12-19T17:41:16Z. Fork count is repository metadata, not active derivative/user count. GitHub API source: https://api.github.com/repos/profikid/fm1-break-choppah .
- **Release/download snapshot:** latest published release remains v1.6 (2026-11-23). GitHub release assets report 1,955 downloads for choppah-1.6.fwsc, 38 for choppah-1.6-app.bin and 24 for SHA256SUMS at retrieval time 2026-12-20. Asset downloads are not unique devices or installs. Release: https://github.com/profikid/fm1-break-choppah/releases/tag/v1.6 .
- **Catalogue:** FM-1 Firmware Directory page retrieved 2026-12-20 reports its latest update 2026-12-19 and additions/updates across many unrelated firmware projects; it does not indicate a CHOPPAH release today: https://fm1-editor.com/firmware/ . Rackears lists CHOPPAH 1.6, updated 19 Dec, 32 GitHub stars and newer-chip compatibility: https://www.rackears.io/patches/choppah .
- **Other FM-1 ecosystem discovery, excluded from CHOPPAH adoption:** Reddit Ear Olympics above; FM-1 Firmware Developers' Wiki describes SMK-37 hardware compatibility architecture: https://fm1-dev.github.io/wiki/SMK-37.html . This is relevant to broader compatibility, not evidence that the CHOPPAH-SMK37-PRO port passed physical validation.
- **Coverage:** 7 source families queried: GitHub, firmware catalogues/indexes, Mutant references, Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, forums/general web. Search/index retrieval is bounded. Instagram private accounts, Stories, unindexed Reels and many comments are inaccessible; YouTube comments are not exhaustive. Zero results do not prove zero activity.


## Daily watch — 20 December 2026 (08:46 run)

Reporting window: 2026-12-19 08:46 to 2026-12-20 08:46 Europe/Amsterdam.

### Cumulative baseline and new activity
- Carry forward the verified tracker baseline from the 08:24 run: **≥11 independent public mention records; ≥9 distinct feature requests**. Historical completeness remains incomplete; older source-by-source records are only partially preserved.
- **No additional new unique CHOPPAH mention can be confidently added in this 08:46–08:46 window.** The KRATER-KAT post below is already counted as M-012 in the earlier Dec 20 tracker update; its Reddit publication is dated 19 Dec but the precise posting time is not exposed, so do not double-count it or assert it definitely falls after 08:46.
- **Repeat activity on M-012 (KRATER-KAT):** Reddit search surfaced a 20 Dec follow-up asking whether firmware is available yet; the creator replied that the first pack, “Krater Kat - DAY SHIFT” (soul and boom bap collection), would be available on The Firmware Hub the following day. Same Reddit post, not a new mention record. Link: https://www.reddit.com/r/MVaveFM1/comments/1yoex53/i_wanted_an_sp404_in_my_pocket_so_i_made_this_for/ .
- The creator's original post says they fell in love with CHOPPAH and built KRATER-KAT for live hip-hop sampling. It remains a work-in-progress derivative lead; no public firmware repository or installable release was verified in this window. General invitation for feature ideas is not a specific feature request.

### Wider derivative activity (not an independent CHOPPAH mention)
- FLEXOR-R/LOAF BREAKER had maintainer commits on 19 Dec 21:24–21:56 UTC (22:24–22:56 CET), including custom break additions and an ALGORITHM key-label presentation change. This is ongoing activity in an existing CHOPPAH-derived project, not a new public mention or feature request. Latest commit: https://github.com/FLEXOR-R/loaf-breaker/commit/3c9fb7e456f966514713c518c66408c99074fc14 .
- Original CHOPPAH repository changes are maintainer-owned and excluded from independent coverage. The 20 Dec tracker update records upstream SUBWAY bass-editor development; do not treat internal development as external demand or shipped firmware.

### Other relevant search results excluded
- r/MVaveFM1 SEQ-1 v0.4.0, Ear Olympics, FM-1 backlight hack, and other firmware showcases do not explicitly mention CHOPPAH or establish a CHOPPAH lineage relationship. Exclude from CHOPPAH mention/request totals.
- Rackears lists CHOPPAH 1.6 updated 19 Dec; this is a catalogue listing, not independent creator/user coverage. Do not count as a new mention.
- Firmware directory updates on 19 Dec include unrelated projects; no new CHOPPAH release was verified.

### Coverage and limitations
- Source families queried: Reddit (especially r/MVaveFM1), YouTube, publicly indexed Instagram, GitHub, firmware catalogues, forums, and broader public web.
- Instagram remains limited to publicly accessible/indexed posts, Reels, hashtags and creator accounts; private accounts, Stories, unindexed content and many comments are unavailable. YouTube comments and public search indexing are incomplete.
- Reddit result dates are sometimes exposed without exact posting times; records that cannot be placed confidently inside the precise 24-hour window are not counted as new additions.


## Daily watch — 21 December 2026

Reporting window: 2026-12-20 08:43 to 2026-12-21 08:43 Europe/Amsterdam.

### Cumulative totals and community activity
- Carry-forward cumulative lower bounds: **≥11 independent public mention records; ≥9 distinct feature requests**. Historical archive remains incomplete; the source-by-source history is not fully recoverable.
- **New independent CHOPPAH-specific mentions: 0 confirmed.** The KRATER-KAT Reddit thread remains the latest qualifying mention, first seen 19 Dec; its 20 Dec follow-up about a forthcoming Firmware Hub pack is repeat activity on the same post, not a new post or a new mention.
- **New distinct feature requests: 0.** No new explicit capability request found. No confirmed new activity on the tracked Reddit MIDI-clock stability or TRS MIDI OUT comments during this exact window.
- Wider FM-1 creator activity (Ear Olympics and other new catalogue firmware) is excluded unless the author explicitly mentions CHOPPAH or establishes lineage.

### Original CHOPPAH development (maintainer work; not independent adoption)
- PR **#280** merged 20 Dec 08:50 UTC: bass added to SPLIT, with FOLLOW/PLAYS/NOTE/UNDER controls, split-view waveform overlay, SNAP, recording and playback. The session includes the new BASS recording lane and SEQ BASS piano-roll track. Host scenarios passed; device image 556,860 B, .data+.bss 97,148 / 98,304 B, pool 339,000 B. Timing by ear and render frame-time on physical FM-1 remain outstanding. https://github.com/profikid/fm1-break-choppah/pull/280
- PR **#283** merged 20 Dec 09:30 UTC: bass session recording/playback, SEQ BASS track and HIGHWAY display. Host engine 329/329; physical snap timing and render performance remain to be heard/measured. https://github.com/profikid/fm1-break-choppah/pull/283
- PR **#284** merged 20 Dec 13:28 UTC: fixes SEQ hits playing late or replacing one another, improves held-hit waveform loop rendering and several SEQ UX issues. Engine 341/341; device build was not run in that PR and dense-pattern device load remains to be validated. https://github.com/profikid/fm1-break-choppah/pull/284
- PR **#286** merged 20 Dec 14:05 UTC: CHOPPERS points feedback (score, +N, colour strip and bike ring). Host test passed; device image check still required in the PR description. https://github.com/profikid/fm1-break-choppah/pull/286
- PR **#287** merged 21 Dec 06:42 UTC: release-site build now fetches the canonical manual and its images from the CHOPPAH Hub mirror. This is documentation/release-pipeline integration, not firmware functionality. End-to-end tagged release build still needs to exercise the path. https://github.com/profikid/fm1-break-choppah/pull/287
- The original repository README continues to describe a **1.9 development snapshot**. The latest published firmware remains **1.6** (23 Nov 2026). Do not count merged development work as shipped firmware.

### Derivative activity and lineage
- **LOAF BREAKER 0.9.137** appears in the FM-1 Firmware Directory's 20 Dec update. This is a new catalogue-listed version since the prior 0.9.136 snapshot, but catalogue indexing is not itself a unique-user metric. Source: https://fm1-editor.com/firmware/ .
- FLEXOR-R/loaf-breaker also has a commit on 20 Dec 08:43:36 UTC (09:43 CET), adding an Atelier card for a custom GabberKix build: https://github.com/FLEXOR-R/loaf-breaker/commit/6ef8e77a44a82237a659a828acd351f779486cd3 . Treat as meaningful project/creator customization activity, not a new CHOPPAH community mention.
- No commits were returned for Dembow, NyxOverBreaker, SMK37 Pro or KUBYZ in the exact 24-hour GitHub API queries. This is bounded to default-branch recent commits; it does not exclude issue/comment activity, other branches or private work.
- KRATER-KAT remains a CHOPPAH-inspired WIP lead, first seen 19 Dec, no public repo or released installable firmware verified. Its 20 Dec follow-up says the creator planned to publish a first “DAY SHIFT” pack on The Firmware Hub; publication was not independently confirmed in this run.

### Metrics snapshot (retrieved 21 Dec)
- Original GitHub repository: **34 stars, 9 forks, 34 watchers field / 1 subscriber** (GitHub API returns watchers_count equal to stars; subscribers_count is 1 and is the meaningful watcher/subscriber figure). Open issues: 8. Pushed at 2026-12-21 06:42:15 UTC. Source: https://api.github.com/repos/profikid/fm1-break-choppah .
- Latest public release remains **v1.6**. Asset counters at retrieval: choppah-1.6.fwsc **2,049** downloads; choppah-1.6-app.bin **38**; SHA256SUMS **25**. These are cumulative asset downloads, not unique devices or people. Source: https://github.com/profikid/fm1-break-choppah/releases/tag/v1.6 .
- The firmware catalogue currently reports 676 entries in its latest indexed snapshot from 19 Dec; this is catalogue breadth, not active projects/users. Source: https://fm1-editor.com/firmware/ .
- No comparable current install/download metrics were verified for every derivative. Do not mix catalogue installs, GitHub asset downloads, stars, forks or watchers.

### Feature-request implementation audit
- F-003, “Add a sub / hoover / Reese bassline creator”: **Development = Partially implemented**. PR #279's SUBWAY engine, #280 split bass and #283 bass session/SEQ lane make substantial progress in main. **Shipped = Not implemented**; latest public release remains 1.6. Physical FM-1 acceptance for timing, frame time, audio load and long-soak behaviour remains outstanding.
- Other established request statuses remain: TRS MIDI clock input Complete / shipped 1.3; 3/16 slice-loop length Complete / shipped 1.3.1; LOAF-style build/drop transitions Partially implemented / partial in 1.6; TRS MIDI OUT Not implemented / hardware constrained. Historical unitemized request items remain Unverified.
- Development/source status and publicly shipped firmware status must remain separate; merged PRs and host tests do not establish device acceptance.

### Source coverage and retrieval limits
- Seven source families queried: GitHub (original plus Dembow, LOAF, NyxOverBreaker, SMK37 Pro and KUBYZ), firmware directories/catalogues, Mutant references, Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, and forums/general public web.
- GitHub default-branch commit API queried since 2026-12-20 07:43 UTC, with up to 100 original commits and 20 per derivative repository; PR details fetched for #280, #281, #283, #284, #286 and #287. This is not a full scan of all branches, review comments, discussions or contributors.
- Web search results are bounded and do not provide complete social feeds. Instagram coverage is only publicly accessible/indexed content; private accounts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments are not exhaustively retrievable. No private Discord/Facebook coverage. Zero results do not prove zero activity.


## Daily watch — 22 December 2026

Reporting window: 2026-12-21 08:13 to 2026-12-22 08:13 Europe/Amsterdam.

### Cumulative totals and new activity
- Carry-forward cumulative lower bounds: **≥11 independent public mention records; ≥9 distinct feature requests**. Historical archive remains incomplete; the source-by-source history is not fully recoverable.
- **New independent CHOPPAH-specific mentions: 0 confirmed.** The KRATER-KAT creator thread remains the qualifying mention; activity on that existing thread is recorded separately below.
- **Repeat activity on KRATER-KAT:** creator u/Still_North_9969 published a separate Reddit release post for KRATER-KAT Vol. 01 — DAY SHIFT on 21 Dec: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ . This is a new post by the same creator about the same previously tracked project, so count as one new independent public mention record, not a new creator or a new feature request. The original thread also received the creator's explicit clarification that KRATER-KAT was “hugely inspired” by CHOPPAH but built on fm1-base; the new release post independently thanks CHOPPAH for the inspiration. Count the new post once; do not double-count the comment and post as separate project mentions if the tracker deduplicates by public content item.
- KRATER-KAT is now a **released independent CHOPPAH-inspired project**, not merely WIP: GitHub release v1.0.0, free .fwsc asset, release link https://github.com/Julian071799/KRATER-KAT/releases/tag/v1.0.0 . Creator reports testing v1.0.0 on a physical FM-1. It has 8 drum loops, 8 melodies and 8 scratches; no recording, saving or sample import yet. Built on fm1-base with some vibe-coded assistance. Hardware validation is creator-reported, not independently lab-verified.
- Cumulative independent public mention lower bound therefore advances to **≥12**. Distinct feature requests remain **≥9**. New feature requests in this exact window: **0**. Existing records with new activity: **1** (KRATER-KAT project/thread; the new post is separately counted as a mention record, while the earlier thread received follow-up comments).

### Project and derivative activity
- **KRATER-KAT** — add repository https://github.com/Julian071799/KRATER-KAT and release https://github.com/Julian071799/KRATER-KAT/releases/tag/v1.0.0 . Classification: independent CHOPPAH-inspired creator firmware (not a code fork; creator says built on fm1-base). Country unknown. First seen 2026-12-19; latest seen 2026-12-21. Status: released v1.0.0; creator reports physical FM-1 test. It is now one additional released independent creator project, distinct from the three established code derivatives.
- **LOAF BREAKER** remains 0.9.137. Version history says 0.9.137 (19 Dec) adds a kick loudness page with target/match, HOME KICKS page with editable kick rhythms, and lowers CPU use of effects, kick and arpeggiator. Sources: https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker and https://flexor-r.github.io/loaf-breaker/ . No newer version found in this window.
- **Dembow Choppah** surfaced as version 0.2 on SloppyLoops, with a warning to verify support for newer FM-1 flash chips before installation: https://sloppyloops.io/hub/m-vave/fm-1/dembow-choppah?preset=1 . This is a catalogue observation; no new release or commit in the exact window verified.
- **CHOPPAH original**: current FM-1 directory still lists 1.6, updated 23 Nov, and describes 8 classic breaks, 16 slices, 16 patterns and sequencer/drum lanes. Source https://fm1-editor.com/firmware/ . No new public release was found in the 21–22 Dec window. Synthcoders describes current development snapshot as awaiting full hardware testing: https://synthcoders.com/m-vave/fm-1/choppah .
- No new release or meaningful default-branch commit was verified for NyxOverBreaker, SMK37 Pro, KUBYZ BREAKER or CHOPPAH BOY. CHOPPAH BOY remains affiliated and excluded from independent adoption totals.

### Catalogue and ecosystem metrics
- FM-1 Editor directory snapshot crawled 22 Dec: latest update labelled **20 Dec 2026**, **692** listed projects (285 synths, 238 grooveboxes, 32 samplers, 30 chords, 142 generative, 48 tools, 59 games/toys). This is catalogue breadth, not active projects or users. Source https://fm1-editor.com/firmware/ .
- Mutant currently lists LOAF BREAKER 0.9.137 as released two days ago; source https://mutant.cloud/ . Catalogue indexing is not unique installs.
- CHOPPAH repository GitHub stars/forks/watchers and 1.6 asset downloads were not refreshed via an authoritative live API in this run. Preserve prior dated snapshot (21 Dec: 34 stars, 9 forks, 1 subscriber; release asset counters 2,049 .fwsc, 38 .bin, 25 checksums) as historical, not today's values. Do not present them as 22 Dec metrics.
- No reliable current install/download counts for KRATER-KAT or the named derivatives were verified. GitHub release existence is not a download count.

### External community coverage
- New post: KRATER-KAT Vol. 01 — DAY SHIFT free release, creator u/Still_North_9969, Reddit r/MVaveFM1, 21 Dec, positive/creator announcement: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ .
- New meaningful comment on existing KRATER-KAT thread: creator clarifies direct inspiration from CHOPPAH and says KRATER-KAT is built on fm1-base: https://www.reddit.com/r/MVaveFM1/comments/1yoex53/i_wanted_an_sp404_in_my_pocket_so_i_made_this_for/ .
- Wider ecosystem news: DanZai's 22 Dec roundup covers six new FM-1 firmwares (MT-32/GM-GS, ESQ-1, drone, vaporwave TV, Apollo breakbeats and dub techno): https://danzaimusic.com/ . This is adjacent ecosystem coverage, not a CHOPPAH mention and excluded from independent CHOPPAH mention totals.
- No other qualifying new CHOPPAH-specific YouTube or indexed Instagram mention verified.

### Feature-request audit
- No new feature request. KRATER-KAT's release description explicitly says it currently has no recording, saving or sample import; this is a statement of current limitations, not a request, so do not add feature requests absent an expressed desired capability.
- Existing feature statuses unchanged: TRS MIDI clock input Complete / shipped 1.3; 3/16 slice-loop length Complete / shipped 1.3.1; sub/hoover/Reese bass creator Partially implemented in development / not shipped; LOAF-style build/drop transitions Partially implemented / partial in 1.6; MIDI OUT through FM-1 TRS Not implemented / not shipped and hardware constrained. Historical unitemized requests remain Unverified.

### Source coverage and limits
- Seven source families queried: GitHub (repositories/releases), firmware directories/catalogues (FM-1 Editor, Mutant, SloppyLoops, Altstrument, Rackears/Synthcoders), Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram, forums/general web, and independent media.
- GitHub release and repository search results were bounded; no full exhaustive scan of every branch, contributor, issue comment, PR review or release asset counter was completed for all named projects. Web search is not a complete social feed. Instagram is limited to publicly accessible/indexed content; private accounts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments are not exhaustively retrievable. Zero results do not prove zero activity.


## Daily watch — 23 December 2026

Reporting window: 2026-12-22 08:15 to 2026-12-23 08:15 Europe/Amsterdam.

### Cumulative totals and activity
- Cumulative lower bounds: **≥13 independent public mention/comment records; ≥10 distinct feature requests**. Historical archive remains incomplete.
- **New independent posts:** 0 confirmed.
- **New meaningful comment records:** 1 confirmed on the existing KRATER-KAT release thread. The comment suggests adding USB-stick support or an SD-card modification for sample storage: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ . Exact posting time is not exposed; dated 22 Dec in the retrieved thread.
- **New feature requests:** 1. Normalized as “Support external USB storage or an SD-card modification for sample storage/import.” Label: explicit suggestion (phrased “you might want to add”); source: independent Reddit commenter, r/MVaveFM1; sentiment constructive. USB and SD are alternative implementation routes for the same desired capability; retain as one request pending clearer separate demand.
- Another 23 Dec comment says “DROP THIS TODAY”; classify as generic enthusiasm/reaction, not a feature request. It is activity on the same thread, not a new post. Do not inflate independent creator counts.
- KRATER-KAT creator's original and release posts remain deduplicated as separate content items already included in prior totals. Do not add them again.

### Project / catalogue developments
- **CHOPPAH original:** GitHub topic index says repository updated 22 Dec. Current README describes 1.9 development snapshot and explicitly says physical FM-1 CPU, timing, flash-write and long-soak acceptance is still required. No new public firmware release verified. Sources: https://github.com/profikid/fm1-break-choppah and https://github.com/profikid/fm1-break-choppah/releases .
- **LOAF BREAKER:** Firmware Hub home/index lists 0.9.137, released 19 Dec. Its list view reports approximately 1,759 installs and 316 this week in one crawl, while another current crawl reports 1,753 installs and 310 this week. Preserve the discrepancy; these are cumulative catalogue installs and weekly installs, not unique users and not 24-hour deltas. Sources: https://thefirmwarehub.com/firmware/loafbreaker/ and https://thefirmwarehub.com/?view=list .
- **CHOPPAH catalogue installs:** Firmware Hub card reports 2,147 installs for CHOPPAH 1.6 and 34 GitHub stars. This is a current crawl, not a measured daily increase: https://thefirmwarehub.com/firmware/choppah/ .
- **KRATER-KAT:** no newly verified release after v1.0.0. Creator-reported physical FM-1 test remains the available hardware evidence; no independent install count was found.
- **Dembow, NyxOverBreaker, SMK37 Pro, KUBYZ and CHOPPAH BOY:** no new release or substantive change verified in this window. CHOPPAH BOY remains affiliated and excluded from independent adoption totals.
- New broad FM-1 repository discovery: GitHub's M-VAVE topic index surfaced Niagara Drift (evanyerburgh/niagara-drift), updated 22 Dec, and FRASIL (styvesgoupil/frasil), updated 8 Dec. Neither is demonstrably CHOPPAH-derived or explicitly CHOPPAH-inspired in the surfaced evidence; classify as wider FM-1 ecosystem, not a CHOPPAH derivative or mention. Source: https://github.com/topics/m-vave .

### Hardware compatibility / risk
- Current CHOPPAH README claims compatibility with newer FM-1 flash hardware UC25HQ80; Firmware Hub card identifies newer chip 0xB36014 support. Keep the compatibility statement tied to the published 1.6 build, not automatically to unvalidated 1.9 development.
- Piano & Synth Magazine's updated 22 Dec firmware guide warns that M-VAVE changed the FM-1 flash chip on newer units and that incompatible custom firmware may brick devices. Users should check each firmware's compatibility notes and recovery procedure: https://pianoandsynth.com/m-vave-fm-1-custom-firmware-collection/ .
- LOAF Firmware Hub listing also explicitly says newer 0xB36014 chip supported. This is catalogue/maker metadata, not independent laboratory validation.

### Feature request implementation audit
- New F-010: external USB storage or SD-card mod for sample storage/import — **Development: Unverified / not implemented evidence unavailable; Shipped: Not implemented in KRATER-KAT v1.0.0**. Creator's release notes say sample import is not yet available, but no commitment to implement this suggestion. This is a KRATER-KAT request, not a CHOPPAH firmware request.
- Existing CHOPPAH request statuses unchanged: TRS MIDI clock input Complete / shipped 1.3; 3/16 slice-loop length Complete / shipped 1.3.1; sub/hoover/Reese bass creator partially implemented in development / not shipped; LOAF-style build/drop transitions partially implemented / partial in 1.6; TRS MIDI OUT not implemented / hardware constrained.
- Do not transfer KRATER-KAT's sample-import request to CHOPPAH feature-demand totals.

### Source coverage and limits
- Seven source families searched: GitHub (repositories/topics/releases), The Firmware Hub, FM-1 Editor/firmware directories, Mutant/catalogue references, Reddit/r/MVaveFM1, YouTube, publicly indexed Instagram and wider public web/forums. Platform/source-family count is seven; subdomains and multiple catalogues are grouped.
- GitHub topic results and web search are bounded; this run did not exhaustively enumerate all repository branches, PR reviews, contributors or asset download counts for every derivative.
- Instagram coverage is limited to publicly indexed material; private accounts, Stories, unindexed Reels and many comments are unavailable. YouTube comments are not exhaustive. Search-engine silence is not proof of no activity.


## Daily source notes — 2026-12-25

- **Window checked:** 2026-12-24 08:05 to 2026-12-25 08:05 Europe/Amsterdam.
- **Result:** 0 newly verified independent CHOPPAH-specific mentions; 0 new feature requests; 0 independently timestamped repeats with new activity in this exact window. Cumulative historical lower bounds remain ≥13 independent mention records and ≥10 distinct requests; historical completeness remains incomplete. The KRATER-KAT Reddit release thread had creator replies on 2026-12-23, outside this window; do not carry them forward as today's activity.
- **Catalogue snapshot, 2026-12-25:** The Firmware Hub home reports CHOPPAH 1.6 at **2,246 installs / 430 weekly installs / 46 ratings / 4.8**, and LOAF BREAKER 0.9.137 at **1,840 installs / 280 weekly installs / 60 ratings / 4.8**. These are catalogue-reported counts, not unique devices or people. Source: https://thefirmwarehub.com/ (retrieved 2026-12-25). CHOPPAH detail card still showed 2,221 installs in a stale separate crawl; prefer the home-page 2,246 snapshot and record the discrepancy rather than interpreting 25 as a precise daily gain.
- **Independent discovery/catalogue:** FWRadar indexed CHOPPAH 1.6 on 2026-12-25 with **33 GitHub stars and 3,945 GitHub release downloads**. This differs from GitHub/Firmware Hub snapshots (34 stars); treat crawler metrics as a separately sourced snapshot, not an exact trend. Source: https://fwradar.com/p/m-vave-fm-1/custom-firmware .
- **Original development:** recent commits in the original repository update the manual and clips for the new multi-bus FX architecture. One verified commit: https://github.com/profikid/fm1-break-choppah/commit/8687dc8aa676defd280a700afe409b556d7acc0b . This is upstream engineering, not independent adoption. Public README still calls the firmware a 1.9 development snapshot and says physical FM-1 CPU, timing, flash-write and long-soak acceptance are required before hardware validation: https://github.com/profikid/fm1-break-choppah . No new public tagged release verified.
- **Derivative activity:** NyxOverBreaker has recent repository history including a rename of build artifacts to nyxoverbreaker; this is project maintenance, not a new release. Latest surfaced commit: https://github.com/nyxover/loaf-breaker/commit/5d99ffe6a078b0f5b5806b1a59622d1588101c42 (dated 2026-12-06, outside the 24h window). SMK37 Pro's porting guide/backup instructions and KUBYZ analytics instrumentation are older commits, not today's activity. KRATER-KAT's 48-second simulator demo commit is dated 2026-12-20, outside the window: https://github.com/Julian071799/KRATER-KAT/commit/ce9a8d6400b2b4fd2b5476f1a6853f020f3b9eb7 .
- **Community:** Reddit search surfaced KRATER-KAT's 21 Dec release post and 22 Dec demo post, plus 23 Dec replies about sample import and Firmware Hub listing. All are outside today's exact window; retain as existing records, do not count as new today. Sources: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ and https://www.reddit.com/r/MVaveFM1/comments/1yqxdx5/i_turned_my_fm1_into_a_tiny_hiphop_dj_setup_heres/ .
- **Coverage:** 7 source families queried: GitHub, Firmware Hub, FWRadar, Mutant, Reddit, YouTube, and public indexed Instagram/general web. GitHub commit retrieval was limited to the latest 10 commits per repository for six accessible repositories; the supplied Dembow repository path returned 404 through the connector. Web search is indexed/bounded. Instagram private accounts, Stories, unindexed Reels and many comments are inaccessible; YouTube comments are not exhaustive.
- **Counting:** CHOPPAH BOY remains affiliated and excluded. KRATER-KAT remains an independent CHOPPAH-inspired project (not a code fork); LOAF is an independent derivative; NyxOverBreaker and KUBYZ are downstream lineage. Catalogue installs, GitHub release downloads, stars and commits are not unique-user measures.


## Daily watch — 26 December 2026

**Window checked:** 2026-12-25 08:15 to 2026-12-26 08:15 Europe/Amsterdam. Historical completeness remains incomplete; all cumulative figures are lower bounds.

### Executive counters
- Cumulative independent public mention records: **≥13** (unchanged; no newly verified qualifying CHOPPAH-specific independent post/comment in this exact window).
- Cumulative distinct feature requests: **≥10** (unchanged).
- New independent mentions: **0 verified**. New feature requests: **0 verified**. Previously tracked records with new activity: **0 verified**.
- Seven source families queried: GitHub, Firmware Hub, Mutant, other firmware indexes, Reddit/r/MVaveFM1, YouTube, and public indexed Instagram/general public web.

### Release correction: CHOPPAH 2.0
- **Important late-discovered correction to the 25 Dec report:** CHOPPAH **2.0 was publicly released on 25 Dec 2026**, from commit **4c902cea** (merged at 03:47 UTC / 04:47 Amsterdam). It was missed in the previous morning's report. The release time falls just before this run's exact 24-hour window, so record it as a newly verified release discovered today, not as a release published inside this window.
- Firmware Hub identifies release 2.0, dated 25 Dec, built by GitHub Actions from 4c902ce, signed, and compatible with newer flash chip identity 0xB36014. Hub crawl snapshots conflict: individual CHOPPAH page showed 2,424 installs; home page showed 2,324 installs and 445 weekly. Preserve as separate snapshots; do not infer a 100-install delta.
- 2.0 is a substantial change: break-first sample performance instrument; 16 slices; split-two-across-bar; 11 pads; loops and one-shots; six-engine mono bass; 128-bar session recorder; six effects on four buses; custom break packs. Four built-in breaks. Release notes describe removal of MATHCORE, FREEZE and TAPE effect, and empty starting patterns compared with 1.6.
- Evidence: https://thefirmwarehub.com/firmware/choppah/ ; https://thefirmwarehub.com/ ; https://altstrument.org/firmware/m-vave-fm-1/choppah ; https://github.com/profikid/fm1-break-choppah/commit/4c902cea8fde694aba452bdd53fdf97fe3bba74e .

### Original repository activity inside the 24h window
- Long-loop pitch correction: https://github.com/profikid/fm1-break-choppah/commit/0fa102f02b456a8502bce5bc2f58902ca0a033e9 — fixes long-loop pitch drift and bar-line jump; engine context storage grows 32 bytes.
- Follow-up memory/image-size adjustment: https://github.com/profikid/fm1-break-choppah/commit/18373a8cde79ee46f331f4c48f4afb924f4eae0e — smaller loop fix to keep image and pool within limits.
- PR #302 merged: https://github.com/profikid/fm1-break-choppah/commit/b8d949161c2eeb08a16afaf30ec62e22236c5de1 — long loops retain pitch.
- Installer correction: https://github.com/profikid/fm1-break-choppah/commit/312df18ad80339948964bf098f82eb159351c5ec — Classic Breaks already on the FM-1 is correctly reported as done, not skipped.
- PR #304 merged: https://github.com/profikid/fm1-break-choppah/commit/652e5be5a05ba7d9c233114f1d176a80f105eec5 . These are upstream engineering, not independent community mentions or external adoption.

### Derivative development
- LOAF BREAKER has two new Atelier/site commits inside the window: https://github.com/FLEXOR-R/loaf-breaker/commit/83ff8a773cc1ca4740f1a8d76ef26bb0e45370a3 (custom build card for next-black, 25 Dec 20:20 UTC) and https://github.com/FLEXOR-R/loaf-breaker/commit/b25e37cac56375a48f4790f0db676bddba995196 (custom build card for next, 25 Dec 13:29 UTC). Treat as active creator customization/web-catalogue work, not new independent mentions.
- Latest surfaced LOAF Hub snapshot: 1,899 installs, 307 this week; listing still shows 0.9.137 released 19 Dec. This is a cumulative catalogue snapshot, not unique users or a 24h delta. https://thefirmwarehub.com/ .
- NyxOverBreaker, Dembow and SMK37 Pro recent-commit searches returned no commits in the exact window. Returned recent-commit samples are capped at 5–10 per repository and do not cover all branches/issues/comments.

### New catalogue candidate — not yet lineage-qualified
- Mutant's current stock index surfaced **WASP CHOPPER**, by **polo317-wav**, firmware identity FM1wasp-latest, marked beta, with maker site/install/download/source actions. This is a new FM-1 chopper-named creator listing worth following: https://mutant.cloud/stock .
- No source repository URL, explicit CHOPPAH ancestry, or independent community mention was verified from the accessible result. Classify **Unknown / candidate FM-1 chopper project**, not an independent CHOPPAH derivative and do not add it to independent CHOPPAH adoption or mention totals until lineage is evidenced.

### Community / feature requests
- No new qualifying Reddit post/comment, YouTube video/comment, indexed Instagram item or forum post was verified in the exact 24h window.
- No new feature request. Existing KRATER-KAT sample-import request remains recurring from earlier comments, but no new activity was verified today.
- Exclude creator-owned promotional material and CHOPPAH BOY from independent adoption totals.

### Coverage limits
- GitHub recent-commit retrieval capped at 10 for original, 8 for LOAF, and 5 for each of Dembow, NyxOverBreaker and SMK37 Pro. Search results are not exhaustive across branches, PR reviews or issue comments.
- Firmware Hub/Mutant counters are provider snapshots, can differ between page crawls, and do not identify unique devices or people.
- Reddit search does not guarantee exact comment timestamps; YouTube comments are not exhaustively indexed. Instagram covers only publicly accessible/indexed content; private accounts, Stories and unindexed Reels are excluded.


## Daily source notes — 2026-12-27

- **Window checked:** 2026-12-26 08:25 to 2026-12-27 08:25 Europe/Amsterdam.
- **Counters:** cumulative independent mention records remain **≥13**; distinct feature requests remain **≥10**; new independent mentions **0 verified**; new feature requests **0 verified**; previously tracked records with new activity **0 verified**. These remain incomplete historical lower bounds. No new qualifying independent community post/comment was found in the returned Reddit, YouTube, indexed Instagram and public-web searches.
- **LOAF BREAKER — major release:** repository activity on 26 Dec produced **1.0.0**, with commits including [release notes](https://github.com/FLEXOR-R/loaf-breaker/commit/9fdbb2bdce9d95de553d74b4031b2924c33e37eb), [VST 0.9.138 / VST-X 0.1.4 notes](https://github.com/FLEXOR-R/loaf-breaker/commit/f8e7c29ec6f3f25236c830ecc96474a87f3d7194), and [first-install settings isolation fix](https://github.com/FLEXOR-R/loaf-breaker/commit/b5832f5652129a57e484b2251c6df53bcbee3739). The latter addresses CHOPPAH settings being misread as LOAF settings on first install, which could silence the first half of the break and suppress the tutorial. This is meaningful derivative development, not a new independent public mention.
- **LOAF follow-on:** [VERSION 22 docs/test commit](https://github.com/FLEXOR-R/loaf-breaker/commit/f55cb18dcb9acf044455cbb42034118b6a9dcfbb), dated 26 Dec 23:02 UTC, is also within the review window. Repository recent-commit retrieval returned eight entries; they include release, compatibility, site/VST and settings work.
- **Original CHOPPAH:** no firmware-code commit in the exact window was returned. The latest two commits are the previous report's archive writes ([tracker](https://github.com/profikid/fm1-break-choppah/commit/a6ea42f37e3999645d8d86ae0ca2bf539ca291be), [daily report](https://github.com/profikid/fm1-break-choppah/commit/e92ccbd70d86fc8e5a27922ad0a30338b3826c9d)); do not count these documentation commits as product development or external contribution.
- **Dembow:** latest returned commits remain 25 Nov 2026 (v0.2.2 branding and v0.2.1 Dub Siren); no activity in this 24h sample.
- **NyxOverBreaker:** latest returned project commits remain 6 Dec 2026; no activity in this 24h sample.
- **SMK37 Pro:** latest returned project commits remain 2 Dec 2026; repository documents backup/porting guide and round-trip CHOPPAH → stock V016 → CHOPPAH testing. No activity in this 24h sample.
- **KUBYZ BREAKER:** latest returned commits remain 1 Dec 2026; no activity in this 24h sample.
- **KRATER-KAT:** latest returned commit remains 20 Dec 2026 (Day Shift simulator showcase); no activity in this 24h sample. Its earlier sample-import/external-storage request remains in the tracker; no new activity found today.
- **CHOPPAH 2.0 distribution snapshot:** FW Radar currently lists v2.0, latest seen 27 Dec 2026, 33 GitHub stars and 3,945 GitHub release downloads. These are provider-reported cumulative downloads, not unique devices/people or a daily delta: https://fwradar.com/p/m-vave-fm-1/custom-firmware . Rackears' 26 Dec page crawl reports v2.0 and 34 GitHub stars: https://www.rackears.io/patches/choppah . GitHub's repository page crawl is older and reports 26 stars / 4 forks: https://github.com/profikid/fm1-break-choppah . Preserve source and crawl-date differences; do not average them.
- **Release metadata caveat:** the current GitHub repository README still describes a “CHOPPAH 1.9 development snapshot,” while current third-party catalogues identify 2.0 as latest. The release commit and catalogue evidence support the 2.0 release, but the stale README wording is a documentation inconsistency worth correcting/monitoring.
- **Compatibility:** Rackears describes CHOPPAH 2.0 as compatible with the newer chip and M-VAVE FM-1; the project README still warns FM1 Open users to restore M-VAVE stock firmware before installing. This is catalogue/documentation evidence, not independent physical acceptance testing.
- **Coverage:** 7 source families queried: GitHub, Firmware Hub/catalogues, Mutant, FW Radar, Reddit, YouTube, publicly indexed Instagram/general public web. GitHub recent-commit result capped at 8 per repository for this run; the requested repos were original, LOAF, Dembow, NyxOverBreaker, SMK37 Pro, KUBYZ and KRATER-KAT. No exhaustive branch, issue-comment, PR-review, watcher or contributor audit was performed. Instagram is public/indexed only; private accounts, Stories and unindexed Reels are inaccessible. YouTube comments and Reddit comment timestamps are incomplete.


## Daily source notes — 2026-12-27

- Window: 2026-12-26 08:25 to 2026-12-27 08:25 Europe/Amsterdam.
- Cumulative independent mentions remain ≥13; distinct feature requests ≥10; new independent mentions 0 verified; new requests 0 verified; previously tracked records with new activity 0 verified. These are incomplete historical lower bounds.
- **LOAF BREAKER 1.0.0** was released 26 Dec. Important first-install fix prevents CHOPPAH's saved settings being misread as LOAF settings, which could silence the first half of a break and suppress the tutorial. Evidence: [1.0.0 release notes](https://github.com/FLEXOR-R/loaf-breaker/commit/9fdbb2bdce9d95de553d74b4031b2924c33e37eb), [settings isolation fix](https://github.com/FLEXOR-R/loaf-breaker/commit/b5832f5652129a57e484b2251c6df53bcbee3739), [VST 0.9.138 / VST-X 0.1.4 notes](https://github.com/FLEXOR-R/loaf-breaker/commit/f8e7c29ec6f3f25236c830ecc96474a87f3d7194), [VERSION 22 docs/test update](https://github.com/FLEXOR-R/loaf-breaker/commit/f55cb18dcb9acf044455cbb42034118b6a9dcfbb). Meaningful derivative development, not a new independent public mention.
- Original CHOPPAH had no firmware-code commit in the exact window; the latest two commits were prior tracker/report archive writes. Dembow latest sampled commits remain 25 Nov; NyxOverBreaker 6 Dec; SMK37 Pro 2 Dec; KUBYZ 1 Dec; KRATER-KAT 20 Dec. No new activity in their returned samples.
- Distribution snapshots: [FW Radar](https://fwradar.com/p/m-vave-fm-1/custom-firmware) lists CHOPPAH v2.0, latest seen 27 Dec, 33 GitHub stars and 3,945 GitHub release downloads. [Rackears](https://www.rackears.io/patches/choppah) crawl 26 Dec reports v2.0 and 34 stars. [GitHub](https://github.com/profikid/fm1-break-choppah) crawl reports 26 stars / 4 forks but is older. Preserve source-specific crawl differences; downloads are not unique people/devices or daily deltas.
- **README inconsistency:** repository README still calls main a “1.9 development snapshot,” while third-party catalogues identify 2.0 as latest. Release commit/catalogue evidence supports 2.0; stale README wording should be corrected or monitored.
- Firmware Hub current index still shows LOAF BREAKER 0.9.137, 1,991 installs and 366 this week; it has not yet reflected repository 1.0.0 in the retrieved crawl. This is a catalogue lag, not evidence that 1.0.0 is absent. Source: https://thefirmwarehub.com/ .
- Seven source families queried: GitHub, Firmware Hub/catalogues, Mutant, FW Radar, Reddit, YouTube, public indexed Instagram/general web. GitHub recent-commit retrieval capped at eight per repository for seven repositories. No exhaustive branch, PR-review, issue-comment, watcher or contributor audit. Instagram excludes private accounts, Stories and unindexed Reels; YouTube comments and Reddit exact comment timestamps are incomplete.


## Daily source notes — 2026-12-27

- Window: 2026-12-26 08:25 to 2026-12-27 08:25 Europe/Amsterdam. Cumulative independent mentions ≥13; distinct requests ≥10; new mentions 0 verified; new requests 0 verified; repeats with new activity 0 verified. Historical totals remain incomplete lower bounds.
- LOAF BREAKER (France, independent derivative) released **1.0.0 on 26 Dec**. Important fix isolates first-install settings so CHOPPAH's saved settings are not misread as LOAF settings (which could silence the first half of a break and suppress the tutorial). Evidence: https://github.com/FLEXOR-R/loaf-breaker/commit/9fdbb2bdce9d95de553d74b4031b2924c33e37eb ; https://github.com/FLEXOR-R/loaf-breaker/commit/b5832f5652129a57e484b2251c6df53bcbee3739 ; VST notes https://github.com/FLEXOR-R/loaf-breaker/commit/f8e7c29ec6f3f25236c830ecc96474a87f3d7194 .
- No CHOPPAH firmware-code commit in exact window; latest original repo commits are previous tracker/report archive writes. Dembow latest sampled commits 25 Nov; NyxOverBreaker 6 Dec; SMK37 Pro 2 Dec; KUBYZ 1 Dec; KRATER-KAT 20 Dec. No new activity in those returned samples.
- CHOPPAH distribution: FW Radar lists v2.0, latest seen 27 Dec, 33 stars and 3,945 GitHub release downloads (https://fwradar.com/p/m-vave-fm-1/custom-firmware); Rackears crawl 26 Dec reports v2.0 and 34 stars (https://www.rackears.io/patches/choppah); GitHub older crawl reports 26 stars/4 forks (https://github.com/profikid/fm1-break-choppah). Preserve source-specific differences; downloads are not unique people/devices or daily deltas.
- README still describes main as a “1.9 development snapshot” despite current catalogues identifying 2.0: stale documentation discrepancy. Firmware Hub currently shows LOAF 0.9.137, 1,991 installs and 366 weekly installs; listing has not caught up with repo 1.0.0 (https://thefirmwarehub.com/).
- Seven source families queried: GitHub, Firmware Hub/catalogues, Mutant, FW Radar, Reddit, YouTube, public indexed Instagram/general web. GitHub commit retrieval capped at eight per repo for seven repos. No exhaustive branch/PR/review/comment/watcher/contributor audit. Instagram excludes private accounts, Stories and unindexed Reels; YouTube comments and Reddit comment timestamps incomplete.


## Daily source notes — 2026-12-28

- Window checked: 2026-12-27 08:41 to 2026-12-28 08:41 Europe/Amsterdam.
- Counters: cumulative independent public mentions remain ≥13; distinct feature requests remain ≥10; new independent mentions 0 verified; new feature requests 0 verified; previously tracked records with new activity 0 verified. These are incomplete historical lower bounds.
- CHOPPAH 2.0 distribution refresh: Firmware Hub detail page reports 2,650 installs and 34 GitHub stars. Index crawls separately returned 2,621 and 2,630 installs with weekly figures 597 and 606. Preserve these inconsistent provider snapshots; do not calculate daily growth or unique users. Sources: https://thefirmwarehub.com/firmware/choppah/ ; https://thefirmwarehub.com/?view=list .
- LOAF BREAKER update: release history verifies 1.0.1, tag loaf-v1.0.1, released 26 Dec 2026. Notes include recovery for devices already affected by the first-install settings collision: GLO → RESET → KEYS AND KNOBS, then SAVE. Firmware Hub index now lists 1.0.1; crawls show 2,098 and 2,102 installs, and 409/413 weekly installs. These are not unique users or exact 24h deltas. Sources: https://reverbose.com/f/loaf-breaker?tab=releases ; https://thefirmwarehub.com/?view=list .
- Catalogue lag correction: the earlier 0.9.137 LOAF listing is superseded in the retrieved Hub index by 1.0.1. Do not continue describing the Hub as stuck on 0.9.137.
- Original repository README still describes main as a 1.9 development snapshot despite the signed 2.0 release and current Hub listing. This is a stale README inconsistency, not evidence that 2.0 is unreleased: https://github.com/profikid/fm1-break-choppah .
- GitHub topic indexing shows the original repository updated 27 Dec, but the surfaced page does not expose a sufficiently clear commit diff/date to classify this as firmware development. Treat as repository activity only. No new firmware-code commit, external contributor, derivative release, or derivative commit in the exact 24h window was independently verified from accessible results.
- No new confirmed CHOPPAH descendant or independent creator firmware was verified. Retain prior classifications: Dembow independent; LOAF independent; NyxOverBreaker downstream of LOAF; SMK37 Pro independent device port; KUBYZ downstream of LOAF; KRATER-KAT independent inspired project (not a code fork); CHOPPAH BOY affiliated/excluded. WASP CHOPPER remains unverified lineage.
- No new qualifying independent post/comment or feature request was verified. Existing KRATER-KAT sample-import/external-storage request remains historical; no new activity found. Bug reports and compatibility fixes are not feature requests.
- Seven source families queried: GitHub, Firmware Hub/catalogues, Mutant, FW Radar/Rackears/Altstrument, Reddit/r/MVaveFM1, YouTube, and publicly indexed Instagram/general web. No complete branch/commit/PR-review/issue-comment/watcher/contributor audit was available. Instagram excludes private accounts, Stories and unindexed Reels; YouTube comments and Reddit comment timestamps are incomplete. Zero found is not proof of zero activity.


## Daily source notes — 2026-12-29

- Window checked: 2026-12-28 08:11 to 2026-12-29 08:11 Europe/Amsterdam.
- Counters: cumulative independent public mentions remain ≥13; distinct feature requests remain ≥10; new independent mentions in exact window 0 verified; new feature requests 0 verified; previously tracked records with new activity 0 verified. Historical totals remain incomplete lower bounds. No new independent post or comment was sufficiently evidenced; catalogue listings and repository commits are not counted as public community mentions.
- **Original CHOPPAH upstream activity:** PR #308 merged 2026-12-29 06:26:56 UTC. It changes pack install, delete and snapshot restore paths to clear banks even when FM-1 INFO reports no breaks, because a bank may still contain an overlay, loops or one-shots. Adds a regression test for an overlay-only bank being cleared when a smaller plain pack is installed. This is meaningful upstream tooling/pack-management correctness work, not independent adoption. Evidence: https://github.com/profikid/fm1-break-choppah/commit/46f6ca460f12b0c2bc5699a14232cfa6317aa975 .
- **LOAF BREAKER:** newest sampled commit is 2026-12-28 22:35:25 UTC and updates the Firmware Hub card / README banner imagery; commit explicitly says no firmware file. 1.0.1 remains latest release (2026-12-26). Evidence: https://github.com/FLEXOR-R/loaf-breaker/commit/579b3027ed26b51adc7595844e323d82703efd62 ; release history https://altstrument.org/firmware/m-vave-fm-1/loaf-breaker .
- **Dembow:** latest sampled commit is 2026-11-25 (v0.2.2 splash branding); no commit in this exact window. **NyxOverBreaker:** latest sampled commit 2026-12-06. **SMK37 Pro:** latest sampled commit 2026-12-02. **KUBYZ:** latest sampled commit 2026-12-01. **KRATER-KAT:** latest sampled commit 2026-12-20. **CHOPPAH BOY:** latest sampled commit 2026-12-16, affiliated and excluded from independent adoption. These dates come from fetching the newest commit returned for each repository, with top-five recent commits sampled.
- **Distribution snapshot:** The Firmware Hub CHOPPAH detail page now reports 2,740 installs and 34 GitHub stars; the homepage reports LOAF BREAKER 1.0.1 with 2,138 installs and 401 weekly installs. FW Radar reports CHOPPAH 3,945 GitHub release downloads and LOAF 3,727 release downloads; these are cumulative GitHub asset downloads, not unique devices/people or daily deltas. Sources: https://thefirmwarehub.com/firmware/choppah/ ; https://thefirmwarehub.com/ ; https://fwradar.com/p/m-vave-fm-1/custom-firmware .
- **GitHub metadata snapshot:** Altstrument reports original CHOPPAH 34 stars, 9 forks (3 active), 1 watcher, 6 contributors, 1,685 commits, 47 closed / 5 open issues, and 231/252 PRs merged, with data dated 2026-12-28. This is a separate provider snapshot; preserve source and date, do not reconcile against other crawls. Source: https://altstrument.org/firmware/m-vave-fm-1/choppah .
- **Independent community coverage:** Reddit search surfaced a 2026-12-28 FM-1 updater detection troubleshooting post, but it does not mention CHOPPAH or a descendant and is excluded from the CHOPPAH mention tracker. No qualifying new CHOPPAH/derivative post, comment, YouTube item or publicly indexed Instagram item was verified. Sources searched include GitHub, Firmware Hub, Mutant/catalogue indexes, FW Radar, Reddit/r/MVaveFM1, YouTube, and public indexed Instagram/general web (7 source families).
- **Coverage limits:** GitHub commit retrieval sampled up to five recent commits for eight repositories; issues/PR search queried five principal repositories with top 10 results each for the date window and returned no matching updated issues/PRs. This is not a full branch, review-comment, watcher or contributor audit. Instagram excludes private accounts, Stories and unindexed Reels; YouTube comments and Reddit timestamps are incomplete. Zero found is not proof of zero activity.


## Daily watch — 30 December 2026

**Window checked:** 2026-12-29 08:42 to 2026-12-30 08:42 Europe/Amsterdam.

### Cumulative totals
- Independent public mention records: **≥13** (historical lower bound; no new qualifying independent mention found in this window).
- Distinct feature requests: **≥10** (historical lower bound; no new feature request found).
- New independent mentions: **0 verified**; repeats with new activity: **0 verified**.
- New feature requests: **0**.
- Do not count the maker's own release notes/catalogue entries or affiliated CHOPPAH BOY as independent mentions/adoption.

### Major upstream release: CHOPPAH 2.1
- Version **2.1**, released **2026-12-29**, confirmed by Altstrument, DJGoons and The Firmware Hub.
- Adds an **Akai S950-style cyclic stretch mode** as the fourth HALF SPEED mode. The release notes say S950 was tried by the maintainer; this is maker-reported device testing, not independent validation.
- Adds MIDI sync without note messages and steadier stacked effects; removes the two-unit LINK feature.
- Release commit: https://github.com/profikid/fm1-break-choppah/commit/df293381d0112eaa99006aa88ab0bfe11ce2c5e0
- S950 feature merge: https://github.com/profikid/fm1-break-choppah/commit/fe4c41b3ed284e29f82fe2cc1893394590640840
- S950 implementation: https://github.com/profikid/fm1-break-choppah/commit/ca58a2e2609389d454fb005439e0abd9f796b03a
- Catalogue evidence: https://thefirmwarehub.com/firmware/choppah/ ; https://djgoons.com/firmware/m-vave-fm-1 ; https://altstrument.org/firmware/m-vave-fm-1/choppah .

### Original repository activity in the 24h window
- 2026-12-30 03:54 UTC: removed 19 CH_* firmware feature switches; commit says device image is byte-for-byte unchanged: https://github.com/profikid/fm1-break-choppah/commit/1ad9246847895631b0bee24bd7cd2f7f5240e756 . This is code cleanup, not a shipped feature or adoption.
- 2026-12-30 03:37 UTC: MIDI clock restart correction after silence; commit explicitly says new MIDI test has not yet been tried on an FM-1: https://github.com/profikid/fm1-break-choppah/commit/772650548ea81572a7e21ad92a8c803b83e30617 . Treat as development work, not hardware-validated release functionality.
- 2026-12-29 09:31–10:10 UTC: S950 mode, release notes and manual updates. These fall within the checked window.
- 2026-12-29 08:02 and 08:15 UTC: MIDI FOLLOW X2 / CC45 and MIDI-in-switch merge; timestamps are before 08:42 window start, so do not count as in-window activity.

### Project review
- LOAF BREAKER: latest sampled commits 28 Dec 22:35 and 20:40 UTC are website/branding artwork only, explicitly no firmware file. Latest release remains 1.0.1 (26 Dec). https://github.com/FLEXOR-R/loaf-breaker/commit/579b3027ed26b51adc7595844e323d82703efd62
- Dembow: latest sampled commit 25 Nov 2026; no in-window update.
- NyxOverBreaker: latest sampled commit 6 Dec 2026; no in-window update.
- SMK37 Pro: latest sampled commit 2 Dec 2026; no in-window update.
- KUBYZ BREAKER: latest sampled commit 1 Dec 2026; no in-window update.
- KRATER-KAT: latest sampled commit 20 Dec 2026; no in-window update.
- CHOPPAH BOY (affiliated): latest sampled commit 16 Dec 2026; excluded from independent adoption.

### Distribution and repository metrics (retrieved 30 Dec)
- The Firmware Hub CHOPPAH 2.1 page reports **2,844 hub installs**, 34 GitHub stars, and compatibility with every FM-1 including newer 0xB36014 flash. Hub installs are catalogue installs, not unique devices/users. https://thefirmwarehub.com/firmware/choppah/
- DJGoons lists CHOPPAH v2.1 dated 29 Dec and 36 GitHub stars: https://djgoons.com/firmware/m-vave-fm-1 .
- Altstrument reports 34 stars, 9 forks (3 active), 1 watcher, 6 contributors, 47 closed / 5 open issues, and 231/252 PRs merged, with data dated 28 Dec: https://altstrument.org/firmware/m-vave-fm-1/choppah . These are dated repository metrics, not all 30 Dec counts.
- Catalogue star counts disagree (34 vs 36); preserve source-specific snapshots, do not average.
- Release asset download totals were not authoritatively refreshed for this run.

### New public mentions and feature requests
- No new independent CHOPPAH-specific Reddit post/comment, YouTube video/comment, indexed Instagram item or forum post was verified in the exact window.
- The official M-VAVE YouTube open-firmware tutorial (published 21 Oct; crawled recently) and wider FM-1 videos are not new CHOPPAH-specific mentions. No new mention counted.
- No new feature request. S950 mode is a maker-shipped feature, not evidence of an external request. The MIDI clock correction is a bug fix, not a feature request.

### Lineage and classifications
- No new CHOPPAH-derived project or port established.
- Keep existing classifications: original CHOPPAH; independent derivatives Dembow, LOAF BREAKER, SMK37 Pro; downstream NyxOverBreaker and KUBYZ BREAKER; independent CHOPPAH-inspired KRATER-KAT; affiliated CHOPPAH BOY; other FM-1 firmware projects remain unknown/unrelated unless direct lineage evidence emerges.

### Coverage and retrieval limits
- Seven source families searched: GitHub, Firmware Hub, Mutant/catalogue indexes, other firmware directories (Altstrument, DJGoons, Rackears), Reddit, YouTube, publicly indexed Instagram/general public web.
- GitHub recent-commit retrieval capped at 8 commits per repository for 8 repositories. It is not a full scan of all branches, contributors, PR reviews, issues/comments or release asset downloads.
- Instagram is limited to publicly accessible/indexed content; private accounts, Stories, unindexed Reels and many comments are inaccessible. YouTube comments and Reddit timestamps are not exhaustively available. Zero results do not prove zero activity.
