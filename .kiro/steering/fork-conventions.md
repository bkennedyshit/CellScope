---
inclusion: always
---

# Fork Conventions

Applies to every task Jules, Kiro, or any other agent runs against this
repository. These are not suggestions.

## Identity

This repo is an **independent fork** of RPCS3. It is not "RPCS3". When
writing documentation, commit messages, or code comments that refer to the
project, use the fork's public name once it is chosen. Use "upstream
RPCS3" to refer to the original project.

## Licensing

- GPL-2.0 is inherited and stays. Every new source file carries the
  two-line GPL header plus a copyright line for the fork author.
- Do not touch `LICENSE`. Do not remove upstream copyright headers.
- Do not add a dependency whose license conflicts with GPL-2.0.

## Branching

- `master` mirrors upstream history. No direct commits.
- `fork-setup` holds meta files like `jules.md`, `FORK_NOTICE.md`, and this
  steering directory. Rebased onto `master` when upstream advances.
- `vector/NN-slug` holds one investigation each. Branch from `fork-setup`.
- Feature branches land into an integration branch, not directly into
  `master`, so rebasing against upstream stays clean.

## Commits

- Imperative subject under 72 characters.
- Body explains *why*, not *what* (the diff shows what).
- Sign-off with `Signed-off-by:` so GPL provenance is intact.
- No "AI" or "automated" language in the message. A commit is a commit.

## Pushing

- Only push to the fork's own remote. Never to `rpcs3/rpcs3`.
- If the agent sees a remote URL containing `rpcs3/rpcs3` in `git remote
  -v`, stop and flag it. The upstream remote must stay detached on this
  clone.

## Communicating with upstream

Don't. This fork does not open PRs, issues, or discussion posts against
upstream. If a bug clearly belongs upstream, note it in the findings log
and let the fork owner decide whether to raise it manually (as a human,
from a human account, with a human-authored description).

## Where to put things

- `jules.md` — top-level brief, do not edit casually.
- `.kiro/steering/` — steering files like this one, auto-included.
- `.kiro/specs/<slug>/` — formal specs for a vector that graduates into a
  real feature (requirements / design / tasks).
- `docs/vectors/NN-slug.md` — design notes for each vector.
- `tools/<name>/` — external helper binaries (e.g. `pinectl`, `rpcs3-dap`).
- `rpcs3/Emu/.../` — emulator changes, always behind a compile- or
  run-time flag.
