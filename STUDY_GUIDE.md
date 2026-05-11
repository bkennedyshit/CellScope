# STUDY_GUIDE — Reading RPCS3 With Intent

A layered reading plan for the fork owner and the AI pair (that's me).
Read top to bottom. Each layer answers a specific question and builds the
vocabulary the next layer needs. Skip none of them. You can read in
short sessions — each section is sized for 20 to 60 minutes of focused
reading, not a day.

By the end you should be able to answer the final question in section 7
without help. That's the point of the guide, not a quiz — it's the
signal that you actually understand the system well enough to decide
where to invest.

---

## How to read, not just what

Three habits before we start:

1. **Read outward from a function, not top to bottom of a file.** Open
   the function, read it, then open each function it calls in a new
   split, two layers deep. Depth matters more than coverage.
2. **Ask one question per section.** Write your answer in plain English
   at the top of a scratchpad. If you can't write a one-paragraph
   answer, you haven't read enough yet.
3. **Take one note per session.** Not a summary. One observation that
   surprised you, in one sentence. Store them in
   `docs/study/observations.md`. These become the seeds of where you
   decide to fork the fork.

---

## Layer 0 — The PS3 itself (read first, no code)

Before reading a single line of RPCS3, you need to know what it's
emulating. This is 30 minutes of external reading, not source.

- **Cell Broadband Engine.** 1 PPE (PowerPC 64-bit, in-order,
  two-way SMT), 7 active SPEs (128-bit SIMD, each with 256 KB of
  "local store" scratch memory), a ring bus called the EIB that moves
  data between them. The SPEs are what made the PS3 hard to develop
  for and hard to emulate.
- **RSX "Reality Synthesizer".** Custom NVIDIA GPU, NV47-ish
  generation, vertex + fragment shaders, no unified shader model.
  Communicates with the PPE/SPEs through a command FIFO.
- **Memory.** 256 MB XDR system RAM plus 256 MB GDDR3 video RAM,
  with separate address spaces. The PS3 lets the CPU read GPU memory
  directly, which causes most of RPCS3's RSX pain.
- **OS.** Sony's CellOS (GameOS), a microkernel-ish hypervisor
  (LV1) + a kernel (LV2). Games only see LV2 syscalls. That's why
  RPCS3's LV2 directory is so large.

Minimum viable mental model: PPE drives the game logic and talks to
SPEs (heavy math) and RSX (drawing). Syscalls go through LV2.
Everything above the hardware was written by Sony and is
reverse-engineered by emulator developers from observed behavior.

Question to answer before moving on: *"If I were writing a PS3
compiler, which code would I put on the PPE and which on the SPEs,
and why?"* If you can answer that, you understand enough to start
reading.

---

## Layer 1 — Process boot and emulator lifecycle

**Goal:** understand how the host (your PC) starts an emulated PS3
session. One session is one game.

### Files to read, in order

1. `rpcs3/main.cpp` — Qt bootstrap, command-line parsing, which
   application subclass gets instantiated. Short.
2. `rpcs3/main_application.cpp`, `rpcs3/main_application.h` — the
   shared base class for GUI and headless paths. Skim.
3. `rpcs3/headless_application.cpp` — the existing headless path.
   Short. Note the gaps; this is Vector 13 territory.
4. `rpcs3/Emu/System.h`, `rpcs3/Emu/System.cpp` — the `Emu` global.
   This is the orchestrator for everything. Big file. Read the public
   API first (`BootGame`, `Load`, `Run`, `Pause`, `Stop`,
   `SetForceBoot`, the `system_state` enum) and then only read the
   methods you need to understand the boot flow.

### Question to answer

*"Trace the call chain from `main.cpp` to the moment the PPU starts
executing the first instruction of a loaded ELF. What are the five
highest-level steps?"*

### What this layer hands the next one

- A mental model of `Emu` as the conductor.
- The names of the subsystems you'll read next: `IdManager`, `VFS`,
  `PPUModule`, `SPUThread`, `RSXThread`.

---

## Layer 2 — Memory, IDs, and VFS (the plumbing)

**Goal:** understand how the emulator represents PS3 memory and
resources to the host.

### Files to read, in order

1. `rpcs3/Emu/Memory/vm.h`, `Emu/Memory/vm.cpp` — the `vm::`
   namespace wraps PS3 virtual memory. `vm::read32`, `vm::write32`,
   `vm::check_addr`. Everything touches these.
2. `rpcs3/Emu/IdManager.h`, `IdManager.cpp` — PS3 kernel gives games
   opaque IDs for every resource (threads, mutexes, events, etc.).
   RPCS3 mirrors that. `idm::make`, `idm::get`. Understand the
   pattern; you'll see it everywhere.
3. `rpcs3/Emu/VFS.h`, `Emu/VFS.cpp`, `Emu/vfs_config.cpp` — the
   virtual filesystem that maps `/dev_hdd0/...` on the emulated PS3
   to real directories on your disk. Read `VFS::GetAll()` and
   `VFS::MountAll()`.

### Question to answer

*"If a game calls `sys_fs_open(\"/dev_hdd0/game/NPUA80134/USRDIR/file.bin\")`,
describe the complete host-side path: which functions are called,
what gets translated, and where the actual `fopen` (or equivalent)
happens?"*

### What this layer hands the next one

- Confidence navigating the big-endian types (`be_t<u32>` etc.).
- The habit of recognizing `idm::` calls as "this is a handle to a
  kernel resource."
- Enough VFS knowledge to understand why a layered mount (Vector 10)
  is a sensible idea.

---

## Layer 3 — PPU: the main CPU

**Goal:** understand how RPCS3 executes PowerPC code. This is where
it starts getting real.

### Files to read, in order

1. `rpcs3/Emu/Cell/PPUThread.h`, `PPUThread.cpp` — the PPU's thread
   state: 32 GPRs, 32 FPRs, 32 VRs (128-bit vector), CR, XER, LR, CTR.
   Read the `ppu_thread` class.
2. `rpcs3/Emu/Cell/PPUOpcodes.h` — the opcode enum. Skim. Come back
   when you need to look up a specific instruction.
3. `rpcs3/Emu/Cell/PPUInterpreter.cpp` — the reference semantics of
   every PPU instruction. Don't read it all. Pick three: an ALU
   instruction (`ADD`), a memory instruction (`LWZ`), and a branch
   (`BC`). Understand those three fully.
4. `rpcs3/Emu/Cell/PPUAnalyser.cpp` — the static analyzer that
   partitions executable code into functions and basic blocks. This
   is the pre-step before LLVM compilation.
5. `rpcs3/Emu/Cell/PPUTranslator.cpp` — converts PPU basic blocks
   into LLVM IR. Big file. Read the class header and pick the same
   three instructions you read in the interpreter. Compare.
6. `rpcs3/Emu/CPU/CPUTranslator.h`, `CPUTranslator.cpp` — shared
   translator machinery. Skim.

### Questions to answer

*"What does it mean for the interpreter and the translator to be
'semantically equivalent', and how would you actually verify it?"*
(Hint: this is Vector 05 in concept form.)

*"Why is there both an analyser and a translator?"*

### Observation habit

When you read the `ADD` instruction in both interpreter and
translator, notice:
- How much code goes into what the CPU documents as "add two
  numbers."
- How condition registers get updated.
- How exceptions are deferred.

That gap between "the manual says one line" and "the emulator says 40
lines" is where accuracy-vs-performance tradeoffs live. Most
emulator work happens in that gap.

---

## Layer 4 — SPUs: the hard part

**Goal:** understand what the PS3 used SPEs for and why RPCS3 has
three different SPU recompilers.

### Files to read, in order

1. `rpcs3/Emu/Cell/SPUThread.h`, `SPUThread.cpp` — the SPU's state:
   128 registers (each 128 bits), 256 KB local store, MFC (memory
   flow controller) for DMAs, channels for inter-core sync. This is
   a weirder machine than the PPU. The local store is **the only
   memory the SPU can directly access**. Everything else is DMA.
2. `rpcs3/Emu/Cell/MFC.cpp`, `MFC.h` — the DMA engine. How SPUs
   pull data in and push data out.
3. `rpcs3/Emu/Cell/SPUOpcodes.h`, `SPUInterpreter.cpp` — again, pick
   three instructions (an ALU op, a DMA op like `WRCH`, a branch)
   and understand them fully.
4. `rpcs3/Emu/Cell/SPUAnalyser.cpp` — SPU analysis, harder than PPU
   because SPU code is often tiny kernels dynamically uploaded and
   swapped.
5. `rpcs3/Emu/Cell/SPURecompiler.h` — the base class.
6. `rpcs3/Emu/Cell/SPUASMJITRecompiler.cpp` — asmjit-based x86
   recompiler (fast to compile, slower code).
7. `rpcs3/Emu/Cell/SPULLVMRecompiler.cpp` — LLVM-based recompiler
   (slow to compile, faster code). This is where the stutter most
   users complain about comes from.
8. `rpcs3/Emu/Cell/SPUCommonRecompiler.cpp` — shared infrastructure.

### Questions to answer

*"Why does the PS3 game developer manually schedule code onto SPUs,
while for a PC game the scheduler is the OS? How does this change
what an emulator has to do?"*

*"Where does SPU stutter actually come from? Name three places in
the code where it could be introduced."* (Hint: look at LLVM
compile time, cache warmup, and DMA stalls.)

### Why this is "the hard part"

The SPU's programming model (explicit DMA, local store, channels)
has no direct mapping to modern x86/ARM. Every SPU emulator makes
choices about how to represent 128-bit vectors, how to handle the
branch hint instructions, how to model the DMA-induced data
dependencies. The reason there are three recompilers is that no
single choice dominates on all games.

**This is probably where your fork has the most meaningful ground
to claim.** Not because you'll rewrite LLVM, but because the
ergonomics of diagnosing SPU compatibility issues are genuinely
underserved. (See the RSX comment below on RenderDoc; we need the
SPU equivalent.)

---

## Layer 5 — RSX: the GPU

**Goal:** understand how RPCS3 translates PS3 GPU commands to
modern Vulkan or OpenGL.

### Files to read, in order

1. `rpcs3/Emu/RSX/RSXThread.h`, `RSXThread.cpp` — the thread that
   consumes the FIFO. The heart of the GPU emulation.
2. `rpcs3/Emu/RSX/RSXFIFO.cpp` — the command parser. PS3 GPU
   commands come in as a stream of methods + args; this turns them
   into calls.
3. `rpcs3/Emu/RSX/rsx_methods.h`, `rsx_methods.cpp` — the table
   that maps PS3 GPU method IDs to handlers. This is where the PS3's
   NV47 command set lives.
4. `rpcs3/Emu/RSX/Program/` — shader decompiler. Reads PS3 vertex
   and fragment shader bytecode, produces GLSL/SPIR-V. Read the base
   classes first (`RSXFragmentProgram`, `RSXVertexProgram`) then
   the backend-specific outputs.
5. `rpcs3/Emu/RSX/VK/VKGSRender.cpp` — the Vulkan backend. Big.
   Read the ctor and the main draw path.
6. `rpcs3/Emu/RSX/GL/GLGSRender.cpp` — the OpenGL backend.
   Historically was the primary; Vulkan is now preferred. Read for
   comparison.

### Questions to answer

*"What happens, step by step, between a PS3 game calling a draw
command and a pixel appearing on your monitor?"*

*"Why does changing a shader cause a stutter, and what options does
the emulator have to hide that stutter?"*

### Why reading GL first then VK hurts less

The GL backend reads more like a textbook; Vulkan is more verbose
because of pipeline state objects and descriptor sets. If you're new
to graphics, read GL first, then see how VK does the same thing with
explicit state.

---

## Layer 6 — LV2: the kernel

**Goal:** understand how the emulator services kernel calls the game
makes.

### Files to read, in order

1. `rpcs3/Emu/Cell/lv2/lv2.cpp` — the syscall dispatch table. Skim,
   note the size.
2. `rpcs3/Emu/Cell/lv2/sys_ppu_thread.cpp` — thread creation.
3. `rpcs3/Emu/Cell/lv2/sys_memory.cpp`, `sys_mmapper.cpp` — memory
   allocation.
4. `rpcs3/Emu/Cell/lv2/sys_mutex.cpp`, `sys_cond.cpp`,
   `sys_lwmutex.cpp`, `sys_lwcond.cpp`, `sys_semaphore.cpp`,
   `sys_event.cpp` — synchronization primitives. A lot of games
   live and die on these being fast.
5. `rpcs3/Emu/Cell/lv2/sys_fs.cpp` — filesystem syscalls. The
   front-door that calls through to `VFS`.
6. `rpcs3/Emu/Cell/lv2/sys_spu.cpp` — SPU management, connects LV2
   to the SPU subsystem from Layer 4.
7. `rpcs3/Emu/Cell/lv2/sys_rsx.cpp` — RSX control, connects LV2 to
   the GPU subsystem from Layer 5.
8. `rpcs3/Emu/Cell/Modules/` — HLE (High-Level Emulation) modules.
   These are the `sceXxx` functions from Sony's SDK, reimplemented
   in C++. Pick one you recognize (`cellSysmodule.cpp` is a good
   start) and read it end to end.

### Questions to answer

*"When a PS3 game calls `sceNpManagerGetStatus`, which files get
touched, in which order, between the game's call and the return
value?"*

*"Why does the emulator have both LV2 syscalls and HLE modules?
What's the difference?"*

---

## Layer 7 — Decision time

By now you've read enough to have real opinions. Sit down and answer
these questions in writing. Spend at least 30 minutes. The answers
become the thesis for what this fork actually does.

### Question 1 — Where do you think RPCS3 is weakest?

Not in a "criticism" sense. In an engineering sense. Candidates
from what you just read:

- **SPU recompilation stutter** (Layer 4). The first time a game's
  SPU code is encountered, there's a compile hit. Community
  complains about this constantly. Caching helps but doesn't
  eliminate.
- **Shader compilation stutter** (Layer 5). Same shape. New draw
  patterns create new pipeline state objects that block the render
  thread.
- **LV2 sync primitives** (Layer 6). `sys_lwmutex` is on the hot
  path for many games and has been rewritten multiple times upstream.
- **HLE coverage gaps** (Layer 6). `sys_net`, `cellSync*`, some
  audio modules. Boring, high-impact, under-invested by upstream.
- **Debugging and observability** (cross-cutting). If you're a
  homebrew developer or reverse engineer trying to understand why
  your game doesn't boot, RPCS3 gives you a log and that's about
  it. No DAP, no live FIFO inspection, no SPU local-store viewer
  with symbols. This is the empty quadrant.

### Question 2 — Which weakness do you have a real chance of improving?

Not "could anyone fix this in theory" — "can *you*, with me, with
one build machine, in three to six months of not-quite-full-time
work." The honest answer for most first-fork projects is:

- **Observability wins.** You can meaningfully build a live
  debugger, a structured syscall tracer, a shader mod surface, a
  mod manager, a headless compat harness. Upstream won't do any of
  these because their users are gamers, not developers. Your users
  could be developers and reverse engineers.
- **Boring HLE wins are realistic but unglamorous.** Fix five
  `sceNp*` functions that are stubbed, three games now boot. You
  don't get parade.
- **Core performance wins are unrealistic.** Touching the LLVM
  recompiler to shave 5% is a PhD-level project and upstream is
  already hunting those same gains.

### Question 3 — What's the one-sentence thesis for this fork?

Write it. Something shaped like: *"CellScope is the PS3 emulator
for **[who]** because **[what's unique]**."* If you can't finish
the sentence, you're not ready to decide, which is fine — keep
reading.

A decent candidate sentence, based on what you've said you want:
*"CellScope is the PS3 emulator that treats the running emulator
as a programmable system, exposing every internal event to
external tools so reverse engineers, modders, and AI agents can
drive it."* That's not a feature list; that's a thesis. Everything
the fork does should map to that sentence or not be done.

---

## After Layer 7 — what to build, and whether to build at all

When you have the thesis, re-read `jules.md` with it in mind. Most
of those 15 vectors will feel wrong now and a few will feel exactly
right. The ones that feel right are the first roadmap. The ones
that feel wrong get cut from the brief before any agent sees them
again.

One deliverable I'm happy to help with at that point: rewrite
`jules.md` into `ROADMAP.md`, which is no longer a brief for an
agent but a thesis-driven plan for humans (you, and whoever
eventually joins). The agent brief can be a smaller subset of that
roadmap, per-task, given only when the task is actually runnable.

---

## Reading session cadence

Don't try to read this in a week. Suggested cadence:

- Session 1 (45 min): Layer 0 + Layer 1.
- Session 2 (45 min): Layer 2.
- Session 3 (60 min): Layer 3.
- Session 4 (60 min): Layer 4.
- Session 5 (60 min): Layer 5.
- Session 6 (45 min): Layer 6.
- Session 7 (60 min): Layer 7 — sit down and write the thesis.

That's roughly seven hours of focused reading, spread over as many
weeks as you like. Pair reading with me is fine; send me a file and
I'll read it alongside and answer questions about what's on the
screen. No need to schedule anything.

---

## Side note — building is a separate unlock

This guide is reading-only. It does not require a working local
build. That's intentional. You can read and understand the
architecture without compiling a single line. The build unlocks the
next thing (running probes and measuring things), but reading is
the gate to deciding *which* probe is worth writing in the first
place.

When you want to build, open `BUILDING.md` in this repo and we do
it together. One session, Visual Studio + Qt + Vulkan SDK, first
compile is long but only happens once.
