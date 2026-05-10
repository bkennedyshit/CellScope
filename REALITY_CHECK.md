# Where We Actually Are

Short, honest accounting so we don't drift.

## What exists

- A public fork of RPCS3 at
  `https://github.com/bkennedyshit/CellScope`, GPL-2.0, upstream
  detached, workflows parked, Sponsor cleared, upstream contact links
  removed.
- `jules.md` with 15 exploration vectors anchored to real paths.
- `.kiro/steering/` with the findings log schema, fork conventions, and
  the anti-patterns learned from the first Jules run.
- First Jules run (Vector 01 — PINE IPC v2) merged as PR #1. The code is
  **un-verified**. It has at least these known issues:
    - Never compiled; VM lacked Qt 6.7.
    - Response format for `V2_Negotiate` conflicts with the client
      parser (byte 0 double-duty).
    - `pinectl` is POSIX-only, would break Windows builds if activated.
    - Subscribe/Poll is a hardcoded dummy string loop.
  The cleanup branch `fork-setup-cleanup` reverts the collateral damage
  (Qt downgrade, always-on probe) and re-gates the probe behind a CMake
  option default-OFF. The probe code stays in the tree as a starting
  point, not a working feature.

## What does not exist

- A local build of RPCS3 on your machine.
- Any observed behavior of the V2 probe at runtime.
- A test homebrew that exercises PINE.
- CI on this fork. All upstream workflows are parked.

## Why this matters

Every vector in `jules.md` assumes a working build. Without one, any
code we or any agent produces is speculative. The failure mode we saw
in Run 1 is exactly what happens when an agent is asked to ship code
against a tree it cannot compile: it writes code that looks right and
logs findings that describe its hopes rather than its observations.

## What to do next, in order

1. **Get a local build working on your box.** Windows is fine. This is
   the biggest single step. See `BUILDING.md` for upstream's
   instructions. Rough sizing: 30–90 min setup, 30–60 min first build.
   When this step completes you have:
   - Proof the tree builds on your machine.
   - A `rpcs3.exe` you can run.
   - A reference binary to compare probe-enabled builds against.
2. **Run an existing title or homebrew.** Confirms your setup (BIOS,
   firmware) is functional. No code changes yet. This takes the V2
   probe out of "written in a VM" territory.
3. **Build with `-DRPCS3_FORK_PROBE_01=ON`, connect `pinectl` to
   `rpcs3.exe`.** If the existing code works, keep it. If not (it
   won't — see known bugs above), rewrite it small and right rather
   than defending Jules' version.
4. **Only then assign a second vector to Jules, with evidence required
   in the findings entry.**

## What I can do for you right now, today

- Walk you through the Windows build step by step. I can read
  `BUILDING.md`, compare it to your system, and lay out the shortest
  path from "cloned repo" to "running emulator".
- Scope down Vector 01 to something that actually can be verified on a
  desktop in one sitting, so we have one landed-for-real vector before
  we scale up agent use.
- Draft a tiny test homebrew or find a public one that's safe to
  distribute, so the fork has a built-in smoke test target.
- Build a minimal "compat CI" recipe so once you push the cleanup
  branch, we get automated evidence going forward.

Pick one of those and we start. Trying to plan vectors 2–15 before
Vector 1 has actually run is how we get ten more findings logs that
say "assumed headless, V2 negotiates flawlessly".
