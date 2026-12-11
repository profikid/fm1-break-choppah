# CHOPPAH EDIT — 128-bar session timeline

**Status:** Draft implementation plan  
**Scope:** Firmware only, one implementation PR  
**Target:** `profikid/fm1-break-choppah`  
**Related authority:** `docs/PRD_TAKE_EDITOR.md`, especially the SESSION → PATTERN → BAR → EVENT model.

## Goal

Expand EDIT from its current compact 16-pattern overview into a navigable **128-bar session timeline** while retaining the existing FM-1 session editor, recorder, pattern routing and controls.

The intended capacity is **16 pattern slots × up to 8 bars per pattern = 128 bars**. This is a session-wide capacity, not 128 bars per pattern. Keep the existing 16 pattern slots and their established routing semantics.

## Product behaviour

- SESSION represents one continuous 128-bar address space, with pattern boundaries visible and events positioned at their actual bar within each pattern.
- A pattern occupies its configured duration (1, 2, 4 or 8 bars); empty pattern slots remain empty and do not silently acquire content.
- Preserve the existing ORDER, LINKS and custom CHAIN routing modes. The timeline's linear slot order is an editing/navigation coordinate; it must not rewrite playback routing.
- Provide a full-session overview plus navigable 16-bar windows (eight windows maximum). The current 16-bar window remains the default working view.
- Show the current window/page, selected pattern, bar number and playhead clearly within the 240×240 screen constraints.
- SELECT navigates the selected pattern/bar at overview zoom. EDIT zooms into the selected pattern, then BAR and EVENT as today. SEL + EDIT zooms out.
- ALGORITHM zoom remains available for timeline detail; it must not become an alternate pattern selector.
- Playback, queued launches, pattern loops, custom chains, recording, overdub and punch retain their existing semantics and remain synchronized across pattern boundaries.
- No audio-rendering work is allowed in the display/navigation path.

## Architecture constraints

1. Reuse the recorder's existing event model and pattern table. Do not introduce a second session store or duplicate event buffers.
2. Keep the current per-pattern maximum at 8 bars and the existing 16-slot model unless code inspection proves a format change is unavoidable.
3. Audit all tick arithmetic, bar offsets, viewport bounds, event indexing and casts before changing limits. Event timestamps are currently stored in 16-bit ticks; never increase a duration limit without proving the representation remains safe.
4. Keep old PAT2 recordings readable and byte-compatible. If a format change is genuinely required, provide explicit versioning and migration tests; do not silently reinterpret stored data.
5. The 128-bar view must not imply that every pattern is 8 bars. Respect each pattern's actual configured length.
6. Keep the feature firmware-only. Do not change Hub session editing, pack formats, MCP tools or the SEQ page as part of this PR.
7. Do not change the existing physical control assignments except where a necessary navigation affordance is documented and tested.

## Implementation work

- [ ] Audit current EDIT overview, zoom levels, selected-pattern tracking and playback-follow behaviour.
- [ ] Define a session coordinate mapping from pattern slot + in-pattern bar to session bar (0–127), respecting variable pattern lengths and empty slots.
- [ ] Implement the 128-bar overview and 16-bar viewport navigation without allocating a 128-bar event buffer.
- [ ] Render pattern boundaries, bar guides, event activity, selection and playhead correctly at each zoom.
- [ ] Make SELECT / EDIT / SEL+EDIT navigation predictable at session, pattern, bar and event levels.
- [ ] Preserve follow-playhead behaviour while playing; manual navigation must hold the viewport until the user resumes follow or restarts playback.
- [ ] Ensure queued pattern launch, ORDER / LINKS / CHAIN, pattern loop and loop exit remain unchanged.
- [ ] Verify REC NEW, MERGE, REPLACE, overdub, punch, SAVE/restore and undo/redo across the last bar of one pattern and first bar of the next.
- [ ] Update the canonical editor PRD, firmware manual and status evidence after implementation.
- [ ] Add host scenarios and focused engine/editor tests; run the normal essential firmware build and correctness checks.

## Acceptance criteria

### Capacity and coordinate mapping

- [ ] All 16 pattern slots can each hold 8 bars, yielding a maximum session capacity of exactly 128 bars.
- [ ] A full session is navigable from bar 1 through bar 128 with no inaccessible final bar and no off-by-one errors.
- [ ] Pattern lengths of 1, 2, 4 and 8 bars map to the correct session positions; shorter patterns do not create phantom bars.
- [ ] Empty pattern slots remain visibly empty and do not shift the coordinates of later slots.
- [ ] The selected bar always resolves to the correct pattern slot and local bar.

### UI and navigation

- [ ] The overview can show the complete session and each 16-bar viewport.
- [ ] All eight 16-bar windows are reachable; moving between windows preserves the selected bar and event.
- [ ] The selected pattern, local bar, session bar, viewport and playhead are distinguishable on the 240×240 display.
- [ ] SELECT, EDIT, SEL + EDIT and ALGORITHM behave consistently at every zoom level.
- [ ] Manual navigation does not get overridden by automatic playhead following until follow is intentionally resumed.
- [ ] The display remains responsive; no large per-frame scans or dynamic allocations are introduced.

### Transport and data integrity

- [ ] Playback crosses every pattern boundary without a gap, duplicate event, skipped event or timing drift.
- [ ] ORDER, LINKS and custom CHAIN play exactly as before; editing coordinates do not change playback order.
- [ ] Queued launches and pattern loops still trigger on their configured quantisation boundaries.
- [ ] Recording, overdub, punch and held-event note-off pairing work across pattern boundaries.
- [ ] SAVE, reboot and restore preserve all 128 bars and their events.
- [ ] Existing PAT2 recordings load unchanged.
- [ ] No timestamp overflow, truncation or invalid array access occurs at the final bar.

### Verification

- [ ] Add deterministic host tests for 1/2/4/8-bar patterns, 16 patterns, all 128 session bars, empty slots, viewport edges and boundary transitions.
- [ ] Add EDIT UI scenarios for first bar, bar 16/17, bar 64/65 and bar 128, including navigation and playhead follow.
- [ ] Add regression scenarios for ORDER, LINKS, CHAIN, queued launch, loop, REC, overdub and punch.
- [ ] Run the focused EDIT scenarios, recorder tests, persistence tests and essential firmware build.
- [ ] Record test commands and actual results in `docs/STATUS.md`; do not mark acceptance items complete without evidence.

## Explicit non-goals

- 128 bars per pattern.
- More than 16 pattern slots.
- A new sequencer engine or a replacement for the recorder.
- Reworking the SEQ page.
- Hub/browser editor changes or pack-format changes.
- New MIDI features.
- New effects, generators or audio DSP changes.

## Completion rule

Keep this pull request in **Draft** while any implementation or acceptance item remains incomplete. Mark it ready for review only after the code, tests, documentation and evidence are complete. Do not merge as part of this work.
