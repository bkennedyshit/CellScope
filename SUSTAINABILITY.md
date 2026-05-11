# SUSTAINABILITY — Paying For an Emulator Fork

You raised the real question: agents cost money, maintenance costs
time, and you're not going to update this thing forever without
some combination of help and revenue. Let's be honest about all
three.

## The GPL-2.0 reality for monetization

RPCS3 is GPL-2.0 and this fork inherits it. That constrains but
does not prevent revenue.

### What GPL-2.0 lets you do

- **Sell binaries.** GPL does not prohibit selling compiled
  software. You must provide the source to anyone who receives the
  binary, on request. In practice nobody sells GPL emulator
  binaries because any buyer can legally redistribute, so the
  price collapses to zero.
- **Sell support, services, or installation.** Packaging, managed
  hosting, setup-as-a-service, consulting, custom mod development.
  Red Hat built a multi-billion dollar company on this shape.
- **Accept donations.** GitHub Sponsors, Patreon, Open Collective.
  Upstream RPCS3 runs on Patreon (Nekotekina, kd-11). It's a real
  number but not a living wage for most contributors.
- **Dual-license work you own.** Any code **you write** can be
  licensed separately, to you, under any terms. Only the parts
  derived from RPCS3 are stuck as GPL. A clean, freestanding
  companion tool (say, a commercial compat-testing service that
  drives CellScope headlessly) could be closed-source.
- **Sell ancillary products.** Premium mods, cloud save sync,
  account management, a paid cloud build of CellScope that runs on
  someone else's hardware. None of these are the emulator itself.

### What GPL-2.0 does not let you do

- **Relicense the whole thing.** You can't make CellScope
  proprietary. That door closed when upstream chose GPL-2.0.
- **Ship closed-source patches to the emulator core.** If you
  modify the core and distribute the modified binary, the source
  of your modifications has to be available. This is the main
  constraint on paid features.
- **Take patches from contributors and then close their work.**
  Any PR merged into this fork becomes GPL. Clean.

## Plausible revenue shapes for a GPL fork

Ordered by realistic-to-fantasy.

### 1. Donations, explicitly tied to stated goals

Github Sponsors or Patreon, transparent burn rate, public
milestones (e.g., "at $200/mo we fund one agent run per week on
compat regressions"). Most honest, lowest friction to start. Does
not scale to a salary unless the fork becomes very popular, but
can absolutely cover Jules API costs ($X/mo) if the community
cares about what you're building.

**Realistic ceiling:** cover infrastructure and agent costs.
Maybe a part-time income at the top of the bell curve.

### 2. Paid build / hosted runner

A cloud service where users upload a game dump and get an
automated compat report, screenshots, a saved state, or a
rendered gameplay video. The emulator itself stays free. The
*service* of running it on real hardware with dumped keys and
returning results is the product. Works because most users can't
or won't set up firmware dumps and drivers.

**Legality is murky.** Uploading a copyrighted game and a
dumped-key firmware to a server you run creates liability. You'd
need a terms-of-service that places the burden on the user, and
you'd need to operate out of a jurisdiction where this kind of
service has survived. I would not recommend this as a first
business.

### 3. Custom mod development as a service

If CellScope becomes the mod platform (Vectors 3, 8, 10 from
`jules.md`), then "I build your mod for hire" becomes a thing.
Works for specific niches (fighting game netcode mods, speedrun
tools, accessibility patches for a specific title).

**Realistic ceiling:** side income. Depends on how big the modding
community becomes.

### 4. Training, educational content, consulting

Paid courses on "how a PS3 emulator works," YouTube monetization
for reverse-engineering videos, consulting for game preservation
projects or academic computing-history groups. Reasonable fit for
the thesis of this fork.

**Realistic ceiling:** supplementary. Could be real money for the
right person.

### 5. Sponsorship from companies that want the tooling

This is the most speculative. Security researchers, preservation
institutions, or game developers interested in PS3-era titles
might fund specific features. Someone building a retro game
streaming service might pay for a reliable headless runner.

**Realistic ceiling:** depends entirely on whether the fork
attracts the right notice. Not a plan, a possibility.

### 6. Not-quite-sponsorship: grants

The Software Freedom Conservancy, the Internet Archive, and
academic preservation grants occasionally fund emulator work.
Small dollar amounts, real non-dilutive funding, lots of
paperwork.

## Agent costs, realistically

Rough rates as of late 2025 / early 2026, subject to change and
pricing tier:

- **Claude via API (Opus tier):** roughly $15/M input, $75/M
  output tokens. A substantial Jules-style session on a 15 KLOC
  refactor: maybe $5 to $20. A quick targeted fix: cents. Scheduled
  daily runs against a small task list: $30 to $100/month if
  active.
- **GitHub Copilot:** flat monthly, $10/user/month for standard,
  $19 for business. Doesn't do autonomous multi-file tasks well
  yet but is the cheapest "always on" option.
- **Jules (Google):** free tier at the time you ran it; future
  pricing is uncertain. Probably will settle into a consumption
  model.
- **OpenAI via API (Codex/GPT-5 class):** similar to Claude in
  ballpark, specifics vary by model.

Important: **agents are cost-effective for bursts, expensive for
continuous autopilot**. The "schedule Jules with cron to update
the fork" idea burns money every day and produces low-quality
output most of the time because there isn't always something
useful to do. A better shape is: "when a real user reports a bug
or upstream makes a change worth pulling in, an agent investigates
with a scoped brief." Event-driven, not scheduled.

## The honest three-lane recommendation

Pick one of these, not all three:

### Lane A — Hobby project with no obligation

Public fork, no schedule, no donations accepted, no pressure.
Work on it when you feel like it. Document what you do. Accept
contributions if people send them, but don't chase maintainership.
This is what most open-source forks actually are. Zero revenue,
zero burnout, genuine freedom.

### Lane B — Small sustainable community project

Public fork, public Patreon tier, stated monthly goal shaped
like "cover the agent costs to ingest upstream changes and run
compat tests." You review PRs. You ship one meaningful feature
a quarter. You answer issues in reasonable time. You make a
hundred to a few hundred dollars a month if it lands right. This
is the "looks like a real project" path. It requires roughly
two nights a week forever.

### Lane C — Product, with everything that implies

Private patches on top of GPL core (legal), paid hosted service
(complicated), funded team (needs investment), marketing, all of
it. This is a startup, not a fork. If you ever go here, it'll be
because something about the project surprised you and demanded it,
not because you planned it from day one.

## My actual recommendation

**Lane A for the first three months.** Read the code (see
`STUDY_GUIDE.md`). Build it locally. Write one small feature that
you personally find interesting — not because it's the right
business move, but because it teaches you the emulator. Publish
when you're ready.

At three months, you'll know whether you want to keep going.
That's when you decide between A and B, informed by actual
experience rather than a planning session.

Lane C is a real path but it is not where you start. If the fork
catches lightning, you'll know. Until then, any plan to monetize
a brand-new GPL emulator fork is ahead of the product, not
behind it.

## What I can help with, concretely

- Reviewing your reading of the codebase (Layer-by-layer from
  `STUDY_GUIDE.md`).
- Building locally on Windows. One session.
- One focused feature you actually want to see exist. Probably a
  small observability tool (live syscall viewer? SPU local-store
  inspector? headless compat report?). Short scope, real shipping.
- When you want to open an issue-tracker and accept contributions,
  I can help write the contributor docs that make the fork
  inviting without creating an obligation to maintain.

What I cannot realistically help with: promising a schedule,
running scheduled agents on your behalf, or predicting whether
this fork catches on. Those are business questions, and they
depend on one variable — how much you personally want to keep
showing up for it.
