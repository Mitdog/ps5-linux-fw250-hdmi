# Verified Test Results

## Test environment

- **Console:** retail original PS5 on **firmware 2.50** (owner hardware).
- **Loaders tested:** owner-built loader from this source (USB-fix, initrd-change and 2 GB-VRAM builds); owner boot runs 24, 25 and 26.
- **Display path:** HDMI television (1080p60 verified).
- **Storage:** USB SSD/stick over UAS; separate Linux images on USB.
- **Test owner:** Timmy.

## Results (owner-measured)

### HDMI

- **1080p60 HDMI output works**: five consecutive boots produced native HDMI output, and a fresh USB image also booted with HDMI output.
- 4K at 60 Hz is a known limitation: black screen on some TVs, and the HDMI chip driver does not recover; use 1080p (`amdgpu.force_1080p=1`).

### Boot runs (Run 24, Run 25 and Run 26)

- **One notification box on screen** at boot, then **the Bazzite image loads** (owner report: one box, Bazzite loads).
- Boot runs 24 and 25: two owner boot tests of the loader.
- **Run 26 (Bazzite, 2026-12-19):** booted at **2048 MB VRAM**; full 6-test USB battery **all pass** (209 streams, ~679 GB, 0 USB errors); memory layout unchanged from v2.1. Wi-Fi did not start on Bazzite — known Bazzite issue, not the loader.

### USB stability (Run 23, 2026-12-17)

- **No `memmap=` workaround on the boot line.**
- Loader E820 reserves `0x01000000–0x03fffffff` (16 MB–1 GB); `0x00100000–0x00ffffff` stays System RAM.
- **6-test USB battery**, including a cold boot and the old crash pattern: **all pass**.
- **82,631 probe samples; 0 host-controller errors.**
- Run 26 (release loader, Bazzite at 2 GB): full 6-test USB battery **all pass**; **209 streams, ~679 GB, 0 USB errors**.
- Before the fix, the same load shape faulted at 233.563 s (Run 13), 235.564 s (Run 15), 235.045 s (Run 17) and 232.668 s (Run 18); the 11.00 reference console (Run 16) ran the identical shape clean for 287 s.

### initrd size

- **Old loader:** 26.5 MB and 27.2 MB initrd booted; **50.7 MB and 110 MB stopped** immediately after
  `[FW250-FETCH] mapping target=0xffff800000d08000 size=…`.
- **Initrd-change build:** a **110 MB initrd boots** (Bazzite Deck v3.5.10, kernel 7.3.9) with
  **0 USB errors** on that boot.

## Loader output (console-verified)

- One success notification: `Mitdog 2.50 Linux Loader — ready. Put the PS5 in Rest Mode.` (observed in Runs 24 and 25 as a single box on screen).
- Error notifications only when something fails.
- Terminal summary: loader name, firmware 2.50 and the graphics memory size used.
- Verbose research diagnostics were removed from the source in v2.1.0; the loader prints only its notification and short summary.

## Untested — labelled as such in this release

- **2 GB graphics memory on other images:** only Bazzite at 2 GB was tested (Run 26); **game at 2 GB and Ubuntu at 2 GB are not tested yet**.
- **Ubuntu image on the release loader**: **untested since the initrd change**.
- Universal compatibility across console models, monitors, capture devices, USB enclosures and firmware revisions: **not tested**.
- HDMI audio across all displays: **not tested**.
- Automatic idle/suspend display restoration: **known limitation** (see `KNOWN_LIMITATIONS.md`).

## Reproducibility statement

- The release package is source-only; no prebuilt ELF is distributed.
- The v2.2.0 source builds the release loader with the upstream SDK pinned at **v0.45**; different SDK
  versions may produce a different ELF byte-for-byte. Build from this source and test on hardware you own.
- The release loader's build is reproducible with the pinned SDK: a clean serial build of this source
  reproduces the delivered loader's checksum (verified 2026-12-19 on the release build host).

## Scope

This is a single-console verification on owner hardware. It is not a universal-compatibility claim and
is not claimed as an independently verified world first.
