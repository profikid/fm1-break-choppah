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
