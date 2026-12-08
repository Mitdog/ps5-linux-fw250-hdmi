# Verified Test Results

## Test environment

- **Console:** PS5 on **firmware 2.50** (owner hardware; single test console).
- **Loader:** owner-built ELF from this source (`src/bin/ps5-linux-loader.elf`).
- **Artifact status:** the exact console-tested ELF and its checksum are retained in a private archive outside this public repository; no prebuilt binary or checksum is distributed here.
- **Display path:** HDMI television connected to the console.
- **USB image:** fresh USB stick with a brand-new Linux image (separate installation).
- **Test owner:** Timmy.

## Results

1. **Five consecutive boots:** the owner-built ELF from this source produced native HDMI output on all five boot cycles.
2. **Fresh USB installation:** a new USB stick with a brand-new Linux image also booted successfully with native HDMI output.
3. **Scope:** this is a single-console/single-display-path verification. It is not a universal-compatibility claim and is not claimed as an independently verified world first.

## Known limitation encountered during final validation

After Linux enters automatic idle/suspend, the television responds to keyboard/mouse activity, but the Linux desktop does not become visible again. The underlying cause was not established during release preparation.

This limitation is documented in `KNOWN_LIMITATIONS.md`; it is not a release blocker. Recommended workaround:

- Disable automatic suspend.
- Set screen blanking to **Never**.

## Reproducibility statement

The exact console-tested ELF and its checksum are retained in a private archive outside the public repository. The working source is preserved in `src/`. The public repository contains the source-only distribution and no compiled artifacts. The release team made no additional engineering, optimization or experimental changes after the verified result.

## What was not tested

- Universal compatibility across console models, monitors, capture devices or firmware revisions.
- HDMI audio behavior across all displays.
- Automatic idle/suspend display restoration (known limitation).
- Any feature not covered by the upstream loader.
