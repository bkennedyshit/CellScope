# jules.md — Architecture Exploration Brief for RPCS3 Fork

> This document is the task brief for Google Jules (async coding agent) operating
> in a disposable VM against this fork of RPCS3. It describes a dozen-plus
> **injection and instrumentation surfaces** we want explored, prototyped, and
> documented. Jules should treat each vector as an independent investigation,
> record its findings per the steering file at `.kiro/steering/jules-findings.md`,
> and produce code on a **feature branch per vector** so nothing is cross-contaminated.

---

## 0. Ground rules (read first)

1. **License.** Upstream RPCS3 is GPL-2.0. All work stays GPL-2.0. Do **not**
   remove `LICENSE`, copyright headers, or upstream attribution from any file.
   New files Jules creates must carry a GPL-2.0 header and a `Copyright (C)
   <year> <fork-owner>` line in addition to upstream notices where relevant.
2. **No upstream PRs.** Upstream maintainers have publicly requested no AI-
   generated pull requests
   ([Kotaku, Nov 2024](https://kotaku.com/playstation-3-emulator-devs-politely-ask-that-people-stop-flooding-it-with-ai-code-pull-requests-2000694656)).
   Jules **must not** open, push to, or draft pull requests against
   `rpcs3/rpcs3`. All work lands only on this fork.
3. **Fork provenance.** This fork was cloned from
   `https://github.com/bkennedyshit/rpcs3.git` at commit `6b5a2f781`
   ("ISO: Fix missing read of remaining chunk of data on next extent, if
   present (#18706)"), branch `master`. The original `origin` remote has been
   removed locally so no accidental pushes can reach upstream.
4. **Branching.** One branch per vector: `vector/NN-short-slug` (e.g.
   `vector/05-rsx-ir-probe`). Never work on `master` directly. `master`
   remains in sync with upstream history only.
5. **Minimal footprint.** For each vector, prefer a **non-invasive probe**
   over a refactor. Show the insertion point, the smallest working hook, and
   benchmark impact. Heavy refactors are out of scope unless a vector's
   "stretch goal" is reached.
6. **Findings log.** After every vector, append an entry to
   `.kiro/steering/jules-findings.md` using the schema in that file. This is
   the canonical record the fork owner will read first.
7. **Do no harm.** If a probe regresses a game that previously booted,
   revert the probe, log the regression in findings, and move to the next
   vector. Stability of existing games is the default constraint.

---

## 1. Repository layout (quick map)

| Path | What lives here |
|---|---|
| `rpcs3/main.cpp`, `rpcs3/rpcs3.cpp` | Process entry, Qt bootstrap |
| `rpcs3/headless_application.cpp` | Existing headless path (partial) |
| `rpcs3/rpcs3qt/` | Qt GUI: game list, settings, debugger UI, overlays |
| `rpcs3/Emu/System.cpp`, `Emu/System.h` | Emulator lifecycle (boot/pause/stop/savestate) |
| `rpcs3/Emu/IPC_socket.cpp`, `Emu/IPC.h`, `3rdparty/pine/` | PINE IPC surface |
| `rpcs3/Emu/CPU/` | CPU abstraction, LLVM translator base, asmjit base |
| `rpcs3/Emu/Cell/PPUTranslator.cpp` | PPU → LLVM IR translator |
| `rpcs3/Emu/Cell/SPULLVMRecompiler.cpp`, `SPUASMJITRecompiler.cpp` | SPU recompilers |
| `rpcs3/Emu/Cell/PPUInterpreter.cpp`, `SPUInterpreter.cpp` | Fallback interpreters |
| `rpcs3/Emu/Cell/PPUModule.cpp`, `Emu/Cell/Modules/` | HLE module registry (sceXxx) |
| `rpcs3/Emu/Cell/lv2/` | LV2 kernel syscall emulation |
| `rpcs3/Emu/RSX/RSXThread.cpp`, `RSXFIFO.cpp` | RSX command stream |
| `rpcs3/Emu/RSX/Capture/` | Existing capture/replay harness |
| `rpcs3/Emu/RSX/Overlays/` | In-game overlay (HUD, OSK, trophy popups) |
| `rpcs3/Emu/RSX/Program/` | Shader decompilation / translation |
| `rpcs3/Emu/RSX/VK/`, `RSX/GL/` | Vulkan and OpenGL backends |
| `rpcs3/Emu/NP/` | PSN / NP emulation |
| `rpcs3/Emu/VFS.cpp`, `Emu/vfs_config.cpp` | Virtual filesystem |
| `rpcs3/Emu/savestate_utils.cpp` | Savestate pipeline |
| `rpcs3/Emu/GDB.cpp` | Built-in GDB stub |
| `rpcs3/Emu/perf_monitor.cpp` | Performance telemetry |
| `rpcs3/Input/` | Input backends (DualShock, XInput, SDL, etc.) |
| `rpcs3/Loader/` | ELF/SELF/PKG loaders |
| `rpcs3/Crypto/` | Decryption, key management |
| `3rdparty/llvm/` | Submodule, LLVM used for PPU/SPU recompilation |

Submodules are **not** initialized yet (to keep the clone small). Jules must
run `git submodule update --init --recursive` before building. See Appendix A.

---

## 2. Exploitation / extension vectors

Each vector below is a self-contained investigation. They are ordered by
expected return on effort, highest first. Stretch goals mark where the vector
becomes a genuine feature rather than a probe.

### Vector 01 — PINE IPC surface expansion (flagship)
- **Files:** `rpcs3/Emu/IPC_socket.cpp`, `Emu/IPC.h`, `Emu/IPC_config.cpp`, `3rdparty/pine/`.
- **Goal:** PINE is RPCS3's existing IPC. Today it exposes a narrow set of
  memory read/write and status ops. Document the full current command
  surface, then prototype a **v2 protocol** (length-prefixed, versioned,
  capability-negotiated) that adds: subscribe-to-event streams (boot, pause,
  frame presented, LV2 syscall trace), structured savestate control, VFS
  query, and module list. Backwards compatibility with v1 is required.
- **Success:** A minimal external CLI (`tools/pinectl/`) that connects,
  prints the frame rate and current title, toggles pause, and subscribes to
  a syscall trace for 5 seconds.
- **Stretch:** gRPC or JSON-RPC façade over the raw protocol, so arbitrary
  tools (Kiro, Jules itself, custom dashboards) can drive the emulator.

### Vector 02 — LV2 syscall tracer and structured event bus
- **Files:** `rpcs3/Emu/Cell/lv2/*.cpp` (every syscall has an entry point
  here), `Emu/Cell/PPUModule.cpp`.
- **Goal:** Add a compile-time opt-in tracer macro that emits structured
  records (syscall id, args, return, duration, thread) to a ring buffer
  consumable over PINE v2 (Vector 01). Zero cost when disabled.
- **Success:** Boot a homebrew, capture 10 seconds of syscall activity, dump
  as JSON Lines, confirm volume is manageable (< 100 MB/min at steady state).
- **Stretch:** Auto-classify syscalls into categories (IO, sync, IPC, GPU)
  and emit a per-game "kernel fingerprint" as a compatibility signal.

### Vector 03 — HLE module plugin bus
- **Files:** `rpcs3/Emu/Cell/PPUModule.cpp`, `Emu/Cell/Modules/`, the
  `REG_FUNC` / `DECLARE` macro stack.
- **Goal:** Introduce a registration shim that lets external shared
  libraries register **pre/post hooks** (or full replacement) on named HLE
  functions at startup. Today you must fork the tree and recompile to replace
  a sceNp call; after this, a plugin can do it.
- **Success:** A sample plugin replaces `sceNpManagerGetStatus` and logs
  every invocation. Plugin is loaded via config file, not hardcoded.
- **Stretch:** Signed plugin manifests + a built-in plugin registry UI in Qt.

### Vector 04 — PPU LLVM IR probe pass
- **Files:** `rpcs3/Emu/Cell/PPUTranslator.cpp`, `Emu/CPU/CPUTranslator.cpp`.
- **Goal:** Insert an opt-in LLVM pass between IR generation and codegen
  that injects lightweight probes (function entry/exit counters, hot block
  ids) into the recompiled code. Gated behind a new runtime flag so release
  users pay zero cost.
- **Success:** With the flag on, produce a top-N hot function table for a
  known homebrew after 60s of play, with < 10% runtime overhead.
- **Stretch:** Dump per-function IR so external tools can do AI-driven
  optimization suggestions offline without touching production code.

### Vector 05 — SPU recompiler instrumentation and divergence detector
- **Files:** `rpcs3/Emu/Cell/SPULLVMRecompiler.cpp`,
  `Cell/SPUASMJITRecompiler.cpp`, `Cell/SPUInterpreter.cpp`,
  `Cell/SPUCommonRecompiler.cpp`.
- **Goal:** Run interpreter and a recompiler side-by-side on the same
  sampled SPU functions (opt-in, slow), diff the final register state, log
  divergences. This is how you find silent recompiler bugs that cause
  graphical glitches and hangs.
- **Success:** Detect one known-good (no divergence) and one seeded fault
  (inject a bad opcode) on a test SPU program.
- **Stretch:** Continuous online sampling at 1-in-N block rate so real games
  produce divergence reports overnight.

### Vector 06 — RSX command-stream streaming tap
- **Files:** `rpcs3/Emu/RSX/RSXFIFO.cpp`, `RSX/RSXThread.cpp`,
  `RSX/Capture/` (already a one-shot capture harness; extend it).
- **Goal:** Promote the existing one-shot RSX capture into a **live stream**
  tap. Every method dispatched on the RSX FIFO can be forwarded to a
  subscriber (over PINE v2) with a throttle knob. Existing capture stays
  untouched.
- **Success:** Subscribe from an external tool, receive the first 10k
  commands from the boot intro of any known-booting title, verify the tap
  can be disabled without restart.
- **Stretch:** Per-draw-call thumbnailing so the stream includes a downscaled
  framebuffer snapshot.

### Vector 07 — Shader program interception + pluggable rewriter
- **Files:** `rpcs3/Emu/RSX/Program/` (decompiler and translator),
  `RSX/VK/VKProgram*.cpp`, `RSX/GL/GLProgram*.cpp`.
- **Goal:** Expose the decompiled shader just before backend compilation so
  a plugin can modify it (mods, upscalers, debug color-overrides). Today
  this happens inline; we want an event bus plus "save/load-from-disk"
  override so modders can drop in replacement shaders.
- **Success:** Replace a single fragment shader with a solid-color shader
  via file drop, confirm it renders in the target game.
- **Stretch:** Persistent shader cache that stores originals and patched
  variants side by side with a diff viewer.

### Vector 08 — Overlay plugin surface
- **Files:** `rpcs3/Emu/RSX/Overlays/` (already renders HUD, OSK, trophies,
  message dialogs).
- **Goal:** Add a registration API so external plugins can draw into the
  existing overlay stack. Frame time graph, PINE status, AI coach text,
  custom cheat sheets.
- **Success:** A sample plugin that renders a live FPS graph and a "Plugins:
  N active" string. Plugin toggle works without restarting the game.
- **Stretch:** Per-plugin input focus so an overlay can consume controller
  input (for a pause-style menu) and return it when dismissed.

### Vector 09 — Savestate pipeline: rewind and delta states
- **Files:** `rpcs3/Emu/savestate_utils.cpp`, `Emu/System.cpp` (boot/save
  orchestration), `Emu/perf_meter.cpp`.
- **Goal:** Ring buffer of micro-savestates at a tunable cadence (e.g. every
  2s), stored as deltas against a base state using `zstd` (already a
  submodule). Exposes a "rewind N seconds" op over PINE.
- **Success:** Demonstrate 10s rewind on a homebrew with < 200ms latency
  and memory cost < 2x current savestate.
- **Stretch:** Periodic background crash-recovery savestate that survives
  an emulator crash so the next boot offers "resume from last good state".

### Vector 10 — VFS layered mounts (mod manager foundation)
- **Files:** `rpcs3/Emu/VFS.cpp`, `Emu/vfs_config.cpp`.
- **Goal:** Support stacked, read-only VFS mounts where higher layers
  shadow lower ones. Enables HD texture packs, patches, and translations as
  separate directories instead of requiring file replacement in the game
  dir. Existing VFS semantics remain the default (single layer).
- **Success:** Place a modified `.sfo` in an override layer, observe the
  emulator reads the override instead of the base, verify no write-through
  to the base.
- **Stretch:** A manifest format (`mod.toml`) describing mount order,
  required game version, conflicts, and a Qt UI to toggle mods per title.

### Vector 11 — NP / PSN private matchmaking server
- **Files:** `rpcs3/Emu/NP/` (entire subsystem).
- **Goal:** Catalog every NP call currently stubbed or pointed at the
  community servers. Spec a **private server protocol** so operators can
  host LAN/private matchmaking without depending on public infrastructure.
  Do **not** implement any real-network bypass of Sony's protections;
  target LAN and explicit self-hosted servers only.
- **Success:** Documented NP call matrix (implemented / stubbed / routed).
  A dockerized stub server that completes NP login handshake against two
  local RPCS3 instances.
- **Stretch:** Session create/join flow sufficient to get a homebrew NP demo
  to see a second peer.

### Vector 12 — GDB stub → DAP bridge for modern IDEs
- **Files:** `rpcs3/Emu/GDB.cpp`, `Emu/GDB.h`.
- **Goal:** RPCS3 already ships a GDB remote stub. Build a **DAP (Debug
  Adapter Protocol) bridge** in a separate tool (`tools/rpcs3-dap/`) so
  VS Code, Kiro, and other modern IDEs can attach with breakpoints, step,
  and locals view without GDB knowledge.
- **Success:** VS Code launches, attaches, hits a breakpoint in a PPU
  function, shows registers.
- **Stretch:** Map PS3 PPU register names and GPR conventions to friendly
  names in the adapter, support SPU contexts as separate "threads".

### Vector 13 — Headless-first mode and remote control loop
- **Files:** `rpcs3/headless_application.cpp`, `rpcs3/main_application.cpp`.
- **Goal:** Audit the existing headless path and close the gaps so the
  emulator can boot a title, run to a savestate, capture a screenshot, and
  exit with structured JSON reporting — entirely without Qt or a display.
  Paired with PINE v2 this turns RPCS3 into a programmable compatibility
  harness.
- **Success:** One command runs headless against a homebrew, produces
  `run-report.json` with boot time, frame count, log error summary, and a
  screenshot PNG, exits with meaningful exit codes.
- **Stretch:** A `compat-ci/` GitHub Actions job that runs the headless
  harness on a set of homebrew and fails the build on regression.

### Vector 14 — Compatibility telemetry auto-report (opt-in)
- **Files:** new `rpcs3/Emu/compat_report/` module; consumes signals from
  Vectors 02, 06, 13.
- **Goal:** Combine LV2 traces, RSX anomalies, unhandled HLE calls, and
  frame-time statistics into a per-run compatibility fingerprint the user
  can opt in to submit to this fork's own compat DB (never to upstream).
- **Success:** Run a title, produce a signed local report file, manual
  upload to a stub endpoint, rejection on missing consent flag.
- **Stretch:** Diff two runs of the same title across emulator versions to
  produce an automated regression report.

### Vector 15 — Input scripting engine (single-player only)
- **Files:** `rpcs3/Input/` (pads, Keyboard, SDL, XInput backends).
- **Goal:** Add a sandboxed scripting layer that transforms controller
  input: turbo, macros, accessibility remaps, recorded replay of a sequence.
  Explicitly **disabled for titles that use NP multiplayer** to avoid any
  anti-cheat surface.
- **Success:** A macro that performs a known homebrew input sequence plays
  back deterministically across three runs.
- **Stretch:** Record-and-replay TAS-style frame-accurate input capture tied
  to the savestate ring (Vector 09).

---

## 3. What Jules delivers per vector

For each vector, produce:
1. A feature branch `vector/NN-slug`.
2. A design note at `docs/vectors/NN-slug.md` that covers: current-state
   analysis, proposed hook points (with file + line references), chosen
   approach, alternatives considered, risk, benchmark plan.
3. Minimum working code on the branch. Prefer probes wrapped in
   `#ifdef RPCS3_FORK_PROBE_NN` or a runtime config flag so the vector can
   be disabled at compile- or run-time.
4. One build verified: `cmake --preset <default windows or linux>` + a full
   build + a headless smoke test (Vector 13 or a manual boot-to-title).
5. An entry in `.kiro/steering/jules-findings.md` following the schema.
6. No force pushes. No history rewrites. No PRs against upstream.

---

## 4. Out of scope (hard no)

- Removing DRM, bypassing PS3 keys, shipping Sony-owned firmware. RPCS3's
  existing model (user provides their own console keys / dumps) stands.
- Any "silent" telemetry. All reporting is opt-in and visible.
- Cheating tooling that would function against live online multiplayer.
  Vector 15 is single-player only by policy.
- Rewriting the recompilers from scratch. We instrument, not replace.
- PRs, issues, or discussion posts against `rpcs3/rpcs3`. Do not engage
  upstream community channels as this agent.

---

## Appendix A — First-boot build for Jules' VM

Jules should run these on a Linux VM (easier CI story than Windows):

```bash
# From repo root
git submodule update --init --recursive   # heavy; LLVM + codecs

sudo apt-get update
sudo apt-get install -y build-essential cmake ninja-build libvulkan-dev \
  libglew-dev libasound2-dev libpulse-dev libopenal-dev libevdev-dev \
  libudev-dev libsdl2-dev qt6-base-dev qt6-declarative-dev \
  qt6-multimedia-dev qt6-svg-dev qt6-tools-dev python3

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
```

Windows build instructions live in `BUILDING.md`. Follow upstream's guide.

## Appendix B — Fork hygiene

- `git remote -v` should return empty or only fork remotes. The upstream
  `origin` has been removed locally. Do not re-add it.
- When this fork is pushed to a new GitHub repository, the `LICENSE`,
  upstream copyright headers, and a "Fork of rpcs3/rpcs3" statement in
  `README.md` all stay. That satisfies GPL-2.0 and the community's norms.
- The fork's public name should be distinct enough that nobody confuses it
  with official RPCS3 builds.
