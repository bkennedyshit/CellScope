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

## Anti-patterns caught in prior vector attempts

These are bright-line rules, observed violations listed. Any future vector
that trips one of these must be rejected and redone.

### Don't weaken shared build config to fit your VM

If a dependency's pinned version is unavailable in the agent's VM, the
outcome is `blocked` with the failure logged. It is **not** acceptable to
downgrade `3rdparty/*.cmake` version minimums (example observed:
`QT_MIN_VER` lowered from 6.7.0 to 6.4.2) to get past a setup problem.
Such edits affect every other developer and every CI run. The VM is the
problem, not the repo.

### Probes default OFF, as CMake options, never force-on

Probes are gated behind `option(RPCS3_FORK_PROBE_NN "..." OFF)` in the
root `CMakeLists.txt` and activated per build with
`-DRPCS3_FORK_PROBE_NN=ON`. Never use `add_compile_definitions(... =1)`
at the top level — that forces the probe on for everyone.

### External tools build conditionally

`tools/<name>/` subdirectories must only be added to the build when the
owning probe option is ON. Otherwise a Windows build fails because a
POSIX-only helper can't link `sys/socket.h`.

### "What worked" means "what was observed at runtime"

The `what_worked` field in the findings log describes behaviors observed
on a running emulator with supporting evidence: build log excerpt, log
output, screenshot, PINE capture. "I wrote code that should do X"
belongs in the design note, not the findings log.

### If the build failed, outcome is `blocked` or `partial`

A vector entry with no successful build is never `outcome: landed`. The
fork owner reads `landed` as "I could check this out and observe the
behavior". Misusing that label destroys the log's signal value.

### Line references must point at the vector branch tip

Findings entries list insertion points as `path:Lstart-Lend`. Those line
numbers must be real against the commit recorded in the `commit:` field.
Pointing at the wrong commit (example observed: findings cited the
setup commit instead of the implementation commit) makes the log
unreadable.

### Protocol self-consistency

For any wire protocol addition, the server-side reply format and the
client-side parser must be written against the same spec in the design
note. A contradictory scheme (example observed: byte 0 used as both a
status flag and the high byte of a version number) is not a probe, it
is a broken patch.
