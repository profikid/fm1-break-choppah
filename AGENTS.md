# CHOPPAH: notes for agents

The project's full notes are in `CLAUDE.md`: read them first. This file adds the standing rules on pushing and merging.

## Push, rebase and merge without asking (Laurens's standing rule, 20 Dec 2026)

Laurens has approved these for every session on this repository. Do them; don't stop to ask first.

- **Push.** Commit and push as soon as a change is done. Finished, tested work goes straight to `main`. Work in
  progress that doesn't build or fit yet goes to a branch of its own, pushed there.
- **Rebase a PR.** Rebase its branch onto the newest `main`, resolve the conflicts (settings only grow at the end:
  main's new fields first, the PR's after them), run the tests, and push the rebased branch back over the PR's own
  branch with `git push --force-with-lease=<branch>:<old head sha>`. This holds for a contributor's fork too when the PR
  allows maintainer edits (`maintainer_can_modify`). Keep the contributor as the commit's author.
- **Merge.** Merge a PR once its CI is green.

Still ask before anything outside this: a release (tags, `bump.yml`), deleting branches or history that isn't a PR
rebase, or force-pushing `main`.

If the session itself can't do one of these (its proxy refuses a fork, say), say why in one line and give the exact
command to run. Don't open a new PR in its place unless asked.
