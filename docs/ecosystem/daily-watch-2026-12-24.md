# CHOPPAH ecosystem watch — 2026-12-24

Reporting window: 2026-12-23 08:13 to 2026-12-24 08:13 Europe/Amsterdam.

## Cumulative totals (minimums)
- Independent public mention/comment records: ≥15 (carry-forward ≥13 plus one new KRATER-KAT creator post and one new meaningful sample-loading comment; historical archive incomplete).
- Distinct feature requests: ≥10 (carry-forward ≥10; no new distinct capability after synonym normalization).
- New mention records in this 24h window: 2 (one new creator post, one meaningful comment on existing KRATER-KAT post).
- New distinct feature requests: 0.
- Previously tracked request with new activity: 1 — sample import/external sample loading demand repeated by another commenter.
- Exclude creator's own promotional posts from independent creator adoption totals only when authored by profikid; KRATER-KAT creator posts are independent of profikid and count as community/project coverage. Do not count the same post twice.

## New community activity
1. KRATER-KAT creator u/Still_North_9969 posted a new demo, “I turned my FM-1 into a tiny hip-hop DJ setup”, on 2026-12-22: https://www.reddit.com/r/MVaveFM1/comments/1yqxdx5/i_turned_my_fm1_into_a_tiny_hiphop_dj_setup_heres/ . This is a separate creator post, not a duplicate of the 21 Dec release announcement. It links the free v1.0.0 release and says the creator is considering Vol. 02.
2. On the 21 Dec release thread, a different commenter on 23 Dec said loading their own loops and scratch sounds would be “awesome”: https://www.reddit.com/r/MVaveFM1/comments/1yq2n78/kraterkat_is_out_now_a_free_pocket_hiphop_sampler/ . Normalize with the 22 Dec USB-stick/SD-card suggestion as one request: user-supplied sample import / external sample storage. This is repeat activity, not a second distinct request. Creator response/comments about controls are not requests.
3. No new CHOPPAH-specific independent YouTube or indexed Instagram item verified.

## Original CHOPPAH development (maintainer work; not independent adoption)
- 2026-12-24 02:52 UTC: FX routing refactor — LFO controls moved to tabs; six FX slots now route across four buses plus MASTER, with source bus/send and FX TO/DRY/MIX controls. Backward compatibility for older saves is described. Commit: https://github.com/profikid/fm1-break-choppah/commit/c63a39512279937c89dd92eaafd4e82b6eb2a51f
- 2026-12-24 06:09 UTC: take playback fixes break changes so the first selected break loads before PLAY, rounds change on bar lines, and split changes wait for the bar boundary. Commit: https://github.com/profikid/fm1-break-choppah/commit/4ca8f1c514619f2d24ac893440a96237cd53df45
- 2026-12-24 06:32 UTC: SESSION overview redesign — shots, loops and bass represented as piano rolls, with FX and automation lanes. Commit: https://github.com/profikid/fm1-break-choppah/commit/7267f5b0f4d26e41dc51125501c0b50dda8658ef
- On 23 Dec after 08:13 Amsterdam: PR #297 GLOBAL tabs/SYSTEM redesign merged; PR #298 ARP black-key interface with pack loops/one-shots/effects merged; PR #299 manual clips merged. #297 and #298 host simulator/scenario checks are described in PRs, but not yet seen on a physical FM-1. PR #298 reports 48 B RAM increase and only 820 B image headroom; redraws 164 rows at 25 fps, requiring physical stutter/audio-load testing. Links: https://github.com/profikid/fm1-break-choppah/pull/297 ; https://github.com/profikid/fm1-break-choppah/pull/298 ; https://github.com/profikid/fm1-break-choppah/pull/299 .
- External contributors sarahnvanweeren (#294 RESAMPLE) and a4180p (#278 USB AUDIO) had PRs merged at 05:20 UTC on 23 Dec, before this exact 24h window began. Record them as recent external contributions, not as newly active in this window. #294 reports 365/365 engine checks and creator-reported physical test, but hardware-check record remains unfilled. #278 adds pre-master USB audio capture and CI scenario. Links: https://github.com/profikid/fm1-break-choppah/pull/294 ; https://github.com/profikid/fm1-break-choppah/pull/278 .
- Latest public firmware remains 1.6; main is development, not a release candidate. Do not mark new features shipped.

## Known lineage / project status
- Original: profikid/fm1-break-choppah (Netherlands).
- Independent derivatives: laurorobles/fm1-dembow-choppah (Mexico); FLEXOR-R/loaf-breaker (France); anilalperoner/choppah-smk37-pro (Türkiye, device port).
- Downstream: nyxover/loaf-breaker (France, from LOAF); fortunto2/kubyz-breaker (country unknown, from LOAF).
- Independent inspired creator project: Julian071799/KRATER-KAT (country unknown; based on fm1-base, explicitly inspired by CHOPPAH; v1.0.0 released 21 Dec).
- Affiliated: profikid/choppah-boy (Brazil/Netherlands), excluded from independent adoption.
- Direct GitHub fork search surfaced additional repos including a4180p/fm1-break-choppah and sarahnvanweeren/fm1-break-choppah, plus johnnyboss, leonardoMirabal, axelav, billautomata, onlineOften/choppah_dxGreen and swe24-phon/MVAVE-fm1-snd-slicr. These are fork records/contributor working copies, not active derivative products; do not inflate independent derivative totals.
- LOAF latest public version remains 0.9.137 (19 Dec); no new commits in the exact 24h window. Dembow, NyxOverBreaker and SMK37 Pro recent commit listings show no new commits in the exact window. SMK37 latest inspected commit remains 2 Dec and says round-trip CHOPPAH -> V016 -> CHOPPAH tested; no newer hardware validation evidence.

## Metrics snapshot (retrieved 24 Dec 2026)
- The Firmware Hub CHOPPAH 1.6: 2,221 installs; 34 GitHub stars; rating 4.8 (46 ratings) in indexed listing. Source: https://thefirmwarehub.com/firmware/choppah/ and https://thefirmwarehub.com/?view=list .
- LOAF BREAKER 0.9.137: 1,796 installs, 304 this week, rating 4.8 (60 ratings) in latest hub snapshot. Source: https://thefirmwarehub.com/ .
- Separate crawls show CHOPPAH 2,208 installs / 466 this week and LOAF 1,796 / 304 this week; retain per-snapshot values. “This week” is not a 24h metric; installs are not unique devices or people.
- CHOPPAH GitHub previous dated snapshot: 34 stars, 9 forks, 1 subscriber; not refreshed in this run. Do not claim today's live GitHub count.
- Firmware directory latest update page reports a 22 Dec update; separate 24 Dec news lists new FM-1 firmware projects. Catalogue breadth is not CHOPPAH adoption.

## Wider FM-1 discovery (not CHOPPAH lineage)
- DanZai's 24 Dec roundup identifies LIVEnPERF, Vibe Zoo, HALATION, TĀLA and AMASS-20: https://danzaimusic.com/news/fm-1-firmware-stage-keyboard-animal-loops-dark-tunnel-shruti-box-ms20-patch-synth/
- A second 24 Dec roundup identifies HYDRA, Slow Drift and Cursed Chalice: https://danzaimusic.com/news/
- FM-1 Editor's index reports latest catalogue update 22 Dec, including DEAF, FM338, LOCAL, Pocket, Tessera MIDI and Tranquility Bass: https://fm1-editor.com/firmware/
- GitHub M-VAVE topic index shows Tessera updated 23 Dec and Tonitor updated 17 Dec: https://github.com/topics/m-vave .
- Do not classify these as CHOPPAH derivatives absent explicit lineage evidence.

## Feature request tracker delta
- No new distinct request.
- Existing KRATER-KAT request remains: user-supplied sample import / external sample storage (USB or SD alternative). First suggestion 22 Dec, repeated by another commenter 23 Dec; two independent comments, one normalized capability. Development status unverified; not present in v1.0.0.
- CHOPPAH requests/statuses unchanged: TRS MIDI clock input Complete / shipped 1.3; 3/16 slice-loop length Complete / shipped 1.3.1; sub/hoover/Reese bass creator Partially implemented in development / not shipped; LOAF-style build/drop transitions Partially implemented / partial in 1.6; TRS MIDI OUT Not implemented / hardware constrained. Historical unitemized requests remain Unverified.

## Coverage and limits
- Seven source families: GitHub (repositories, commits, PRs, fork search), Firmware Hub, FM-1 Editor/Altstrument, Mutant references, Reddit/r/MVaveFM1, YouTube, public indexed Instagram and wider public web/forums (grouped).
- GitHub commit search returned a bounded recent list (up to 20 in visible response for original; 20-ish per derivative query); this is not all branches, reviews, issues, or contributor activity. PR details fetched for #278, #294, #297, #298, #299.
- Reddit results surfaced the release thread and new demo post plus comments; not a complete subreddit archive.
- Instagram only publicly accessible/indexed content; private accounts, Stories, unindexed Reels and many comments unavailable. YouTube comments not exhaustive. Search-engine silence is not proof of no activity.
