# Workflows Disabled On This Fork

The original upstream workflows (`llvm.yml`, `qt-ts.yml`, `rpcs3.yml`) live
in this directory unchanged. They are **not** at `.github/workflows/`, so
GitHub Actions will not trigger them automatically on push, pull request,
or schedule. That keeps the Actions tab on this fork quiet and prevents
accidental flagging against the upstream project's CI usage.

## Why renamed, not deleted

1. We want to keep the upstream CI definitions intact as reference when
   authoring fork-specific workflows.
2. Reviving a workflow is a one-line move back into `.github/workflows/`.
3. Deleting them would make future rebases against upstream noisier.

## Turning a workflow back on for this fork

```
git mv .github/workflows.disabled/<name>.yml .github/workflows/<name>.yml
# Edit the workflow so it does not reference upstream-only secrets
# (code signing, Azure blob deploy, etc.) before committing.
```

## Caveats before re-enabling

- `rpcs3.yml` depends on cached build artifacts on Azure and expects
  upstream's secret names. It will fail on this fork without rework.
- `llvm.yml` builds the bundled LLVM — expensive, re-enable only when a
  vector actually needs a fork-hosted LLVM build.
- `qt-ts.yml` regenerates Qt translation files. Harmless, lowest-risk
  workflow to re-enable first.
