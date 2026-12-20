# PS5 Linux Loader — Firmware 2.50

**Status:** Maintained by MitDog. Issues and test reports welcome; support isn't guaranteed.

**AI disclosure:** Developed with AI engineering assistants (Oracle, an AI engineering assistant); every build was tested on real hardware by the owner.

## Summary

This repository is the source for a community `ps5-linux` loader for **PS5 firmware 2.50**. It boots Linux on 2.50 through the upstream rest-mode/wake flow, brings up native HDMI output, keeps USB storage stable under sustained heavy load, supports large initrd images, and accepts up to 2 GB graphics memory (`vram.txt`). It is source-only — you build the loader yourself — and is **not affiliated with Sony Interactive Entertainment**. It builds on the community `ps5-linux` / `ps5-linux-loader` work; the Linux image, kernel and userspace come from the upstream projects or distributions listed below.

## What works

- **Linux boot on firmware 2.50**, through the upstream jailbreak/HEN + Rest Mode + wake flow.
- **Native HDMI output at 1080p60** (verified across five consecutive boots and a fresh USB image).
- **USB storage stability** under sustained heavy reads and writes: the loader's memory map no longer hands Linux the firmware-reserved 16 MB–1 GB window, and the `memmap=` boot-line workaround is not needed. Measured with a 6-test USB battery, including a cold boot and the old crash pattern: all pass; 82,631 probe samples, 0 host-controller errors (Run 23, 2026-12-17).
- **Large initrd images**: the per-file limit is now 256 MiB (was 32 MiB). A 110 MB initrd boots (Bazzite Deck v3.5.10, kernel 7.3.9) with 0 USB errors.
- **2 GB graphics memory on 2.50:** `vram.txt` value `0x80000000` is accepted and was tested at 2048 MB VRAM (Run 26); accepted range is 16 MiB–2 GiB, 16 MiB-aligned. The 512 MiB default is unchanged when there is no `vram.txt`.
- **Owner boot runs (Run 24, Run 25 and Run 26):** Runs 24 and 25 booted with one notification box on screen and the Bazzite image loading; Run 26 booted Bazzite at 2048 MB VRAM and passed the full 6-test USB battery (209 streams, ~679 GB, 0 USB errors; memory layout unchanged from v2.1) (owner-measured).
- **Loader output:** one success notification on the console screen ("Mitdog 2.50 Linux Loader — ready. Put the PS5 in Rest Mode.") and error notifications only if something goes wrong; the terminal prints only a short summary: loader name, firmware 2.50 and the graphics memory size.

## What doesn't work yet

Known limitations; details in [`docs/KNOWN_LIMITATIONS.md`](docs/KNOWN_LIMITATIONS.md).

- **4K at 60 Hz** gives a black screen on some TVs, and the HDMI chip driver does not recover from it. Use 1080p (`amdgpu.force_1080p=1`).
- **The display does not come back after automatic suspend.** Disable automatic suspend and screen blanking.
- **Some Wi-Fi networks are invisible.** The cause is in the closed Wi-Fi chip firmware, not the loader.
- **The 2.50 loader cannot extract the Wi-Fi firmware.** The user copies `lib/nxp/pcieuartiw620_combo_v1.bin` onto the USB boot partition; see [`docs/INSTALL.md`](docs/INSTALL.md).
- **2 GB graphics memory on other images:** only Bazzite at 2 GB has been tested (Run 26); **game at 2 GB and Ubuntu at 2 GB are not tested yet**.
- **Ubuntu image on the release loader**: **untested since the initrd change.**
- **Wi-Fi on Bazzite:** Wi-Fi did not start on the Bazzite image in Run 26; this is a known Bazzite issue, not the loader.

## Requirements

- A PS5 on **firmware 2.50** with the community jailbreak/HEN workflow you already use.
- A PS5 payload listener reachable over your network (the loader is sent to it).
- A supported Linux image on USB (see below).
- USB keyboard/mouse, Rest Mode configured to supply USB power, HDMI Device Link disabled.
- A build host with the upstream `ps5-payload-sdk` (the SDK is not redistributed here).

Supported Linux images:

- The upstream [`ps5-linux-image`](https://github.com/ps5-linux/ps5-linux-image) Ubuntu image.
- [Bazzite Deck for PS5](https://github.com/VivaLaVent/ps5-bazzite-deck) — **linked, not redistributed** here.

The 2.50-specific setup lives on the USB boot partition, next to the loader's other boot files:

```text
bzImage
initrd.img
cmdline.txt
vram.txt
lib/nxp/            Wi-Fi firmware (pcieuartiw620_combo_v1.bin)
```

`vram.txt` sets the graphics-memory size: accepted 16 MiB–2 GiB (`0x04000000`–`0x80000000`), 16 MiB-aligned; when the file is absent the loader uses the 512 MiB default.

## Build

The source is in `src/`; build with the upstream SDK:

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
cd src
make
```

This produces `src/bin/ps5-linux-loader.elf`. The repository ships source only; no prebuilt ELF is included. See [`docs/BUILD.md`](docs/BUILD.md).

## Run

1. Build the loader (above).
2. Start your firmware-2.50 payload listener and send the ELF:
   ```bash
   socat -t 99999999 - TCP:$PS5IP:9021 < src/bin/ps5-linux-loader.elf
   ```
3. Wait for the orange LED to stop blinking and become static (Rest Mode). Only then press the power button.
4. On a successful boot the LED turns white and the desktop appears over HDMI.
5. Prepare the USB boot partition files listed above before booting Linux. `vram.txt` is optional; without it the loader uses the 512 MiB default.

Full procedure, Wi-Fi firmware copy step and safety notes: [`docs/INSTALL.md`](docs/INSTALL.md).

## Test results

Owner-measured on a retail original PS5, firmware 2.50:

- **HDMI:** 1080p60 output works (five consecutive boots; fresh USB image).
- **USB:** 6-test battery, including a cold boot and the old crash pattern — all pass; no `memmap=` on the boot line; 82,631 probe samples; 0 host-controller errors (Run 23, 2026-12-17).
- **initrd:** old loader booted 26.5 MB and 27.2 MB, stopped at 50.7 MB and 110 MB at `[FW250-FETCH] mapping`; the new loader boots a 110 MB initrd (Bazzite Deck v3.5.10, kernel 7.3.9) with 0 USB errors.
- **2 GB VRAM (Run 26, 2026-12-19):** Bazzite booted at **2048 MB VRAM**; full 6-test USB battery **all pass**; **209 streams, ~679 GB, 0 USB errors**; memory layout unchanged from v2.1. Wi-Fi did not start on Bazzite — known Bazzite issue, not the loader.

Untested items are labelled **untested** in [`docs/TEST_RESULTS.md`](docs/TEST_RESULTS.md). This is a single-console verification; it is not a universal-compatibility claim.

## Research notes

- [`docs/USB_LOW_RAM_FIX.md`](docs/USB_LOW_RAM_FIX.md) — the low-RAM window as the USB crash cause, the E820 reserve as the fix, before/after evidence.
- [`docs/INITRD_SIZE.md`](docs/INITRD_SIZE.md) — the old 32 MiB limit, the directory-page change, the new 256 MiB limit, and how to raise it later.
- [`docs/RESEARCH.md`](docs/RESEARCH.md) — HDMI converter bring-up notes.
- [`docs/SOURCE_PROVENANCE.md`](docs/SOURCE_PROVENANCE.md) — upstream baseline, earlier research layers, and v2.0.0 changes.

## Credits and licence

- Loader source: **GNU GPL v3** (`LICENSE`), inherited from the upstream `ps5-linux-loader` project; this release's changes are also GPLv3.
- Upstream foundation: **Cr0wTom** (`ps5-linux-loader`, firmware-2.50 branch, upstream commit `b50bf8b0`, GPLv3), **theflow** and the wider PlayStation homebrew community — full attribution in [`CREDITS.md`](CREDITS.md).
- Upstream and release-team credits: [`CREDITS.md`](CREDITS.md); third-party components and licensing status: [`THIRD_PARTY.md`](THIRD_PARTY.md).
- No proprietary firmware, BIOS/VBIOS images, encryption keys, credentials or restricted third-party material is included.

Use this software only on hardware you own and understand; it may destabilise the console or require recovery. The repository is provided without warranty. Sony, PlayStation and related marks are the property of their respective owners.
