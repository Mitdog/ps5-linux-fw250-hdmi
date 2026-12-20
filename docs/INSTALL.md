# Installation and Test Procedure

This repository is a **source-only** release of the firmware-2.50 `ps5-linux` loader. It ships the
loader source and build instructions; **no prebuilt payload binary is distributed**. It does not ship
a Linux distribution image, a jailbreak/HEN, firmware, BIOS/VBIOS data, keys or exploit-delivery code.

## Before you begin

- Use a PS5 you own and can recover.
- Confirm the console is on **firmware 2.50**.
- Have a supported Linux USB image prepared (see below).
- Have a USB keyboard/mouse available.
- Have a build host with the upstream `ps5-payload-sdk`; build the loader from source first.
- Back up anything important. Homebrew boot flows can fail, reboot, or require recovery.

## Supported Linux images

- The upstream [`ps5-linux-image`](https://github.com/ps5-linux/ps5-linux-image) Ubuntu image.
- [Bazzite Deck for PS5](https://github.com/VivaLaVent/ps5-bazzite-deck) — **linked only, not
  redistributed** here. The 110 MB Bazzite Deck initrd (v3.5.10, kernel 7.3.9) is the large-image
  boot the initrd change was tested with.

Untested combinations are labelled in `TEST_RESULTS.md`: the Ubuntu image on the release loader is
**untested since the initrd change**, and **game at 2 GB and Ubuntu at 2 GB are not tested yet**. The
USB battery on the release loader was tested in Run 26 (Bazzite at 2 GB): **all pass**.

## PS5 settings

1. **Rest Mode / USB power**
   - `Settings` → `System` → `Power Saving` → `Features Available in Rest Mode`
   - Set **Supply Power to USB Ports** to **Always**.

2. **HDMI Device Link**
   - `Settings` → `HDMI` → **Enable HDMI Device Link** — disable it.

3. **Automatic updates / error reporting** (recommended)
   - `Settings` → `System Software` → `System Software Update and Settings`
   - `Settings` → `System Software` → **Report System Software Errors Automatically** — disable.

4. **Display / suspend workaround**
   - Disable automatic suspend.
   - Set screen blanking to **Never**.
   - See `KNOWN_LIMITATIONS.md` for the idle/suspend display-restoration issue.

## Prepare the USB boot partition

The 2.50-specific setup lives on the USB boot partition, next to the loader's other boot files:

```text
bzImage                       Linux kernel
initrd.img                    initrd / initramfs
cmdline.txt                   kernel command line (include amdgpu.force_1080p=1 for 1080p)
vram.txt                      graphics-memory setting (accepted 16 MiB–2 GiB, 16 MiB-aligned; default 512 MiB when absent)
lib/nxp/pcieuartiw620_combo_v1.bin   Wi-Fi firmware
```

**Wi-Fi firmware copy step:** the 2.50 loader cannot extract the Wi-Fi firmware. Copy
`lib/nxp/pcieuartiw620_combo_v1.bin` onto the USB boot partition, keeping the `lib/nxp/` directory
layout. Without it, Wi-Fi may not come up; some networks are invisible regardless (closed chip
firmware; see `KNOWN_LIMITATIONS.md`).

Do not add firmware images, BIOS/VBIOS blobs, keys or proprietary files to the source repository.

## Run the loader

1. Build the loader from source (see `BUILD.md`):
   ```bash
   export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
   cd src
   make
   ```
   This produces the locally built `src/bin/ps5-linux-loader.elf`.
2. Boot the console with your existing firmware-2.50 jailbreak/HEN workflow and start the payload
   listener.
3. Send the locally built ELF:
   ```bash
   socat -t 99999999 - TCP:$PS5IP:9021 < src/bin/ps5-linux-loader.elf
   ```
   Use your own `$PS5IP`; do not hard-code an address from another setup.
4. Wait for the orange LED to stop blinking and become static (Rest Mode). Do not press the power
   button before the LED is static.
5. Press the power button to boot Linux. On a successful boot the LED turns white and the desktop
   appears over HDMI at 1080p.
6. Keep `memmap=` off the boot line. The loader's E820 already reserves the platform window; the
   old `memmap=` workaround is no longer needed.

If the LED is white but HDMI is still black, check the monitor, resolution and HDMI settings first;
see `KNOWN_LIMITATIONS.md` (4K at 60 Hz is a known black-screen case; use `amdgpu.force_1080p=1`).

## Verified test record

Owner-measured on a retail original PS5, firmware 2.50:

- **HDMI:** five consecutive boots produced native HDMI output; a fresh USB stick with a new image
  also booted with HDMI output. 1080p60 verified.
- **USB:** Run 23 (2026-12-17): 6-test USB battery including a cold boot and the
  old crash pattern, all pass; no `memmap=` on the boot line; 82,631 probe samples, 0 host-controller
  errors; E820 reserves `0x01000000–0x03fffffff`.
- **initrd:** old loader booted 26.5 MB and 27.2 MB and stopped at 50.7 MB and 110 MB at
  `[FW250-FETCH] mapping`; the new loader boots a 110 MB initrd (Bazzite Deck v3.5.10, kernel 7.3.9)
  with 0 USB errors.
- **2 GB VRAM (Run 26, 2026-12-19):** Bazzite booted at 2048 MB VRAM; full 6-test USB battery all
  pass; 209 streams, ~679 GB, 0 USB errors; memory layout unchanged from v2.1.

**Tested:** 2 GB graphics memory (`vram.txt` `0x80000000`) on Bazzite (Run 26, 2048 MB VRAM). **Untested:**
game at 2 GB and Ubuntu at 2 GB; Ubuntu image on the release loader since the initrd change.

This is a single-console verification. It is not a universal-compatibility claim.

## If something fails

- Do not repeatedly re-run a failing payload; power-cycle the console before another attempt.
- Check the known limitations and workarounds.
- Use the upstream `ps5-linux` documentation and community channels for exploit/HEN and Linux-image
  issues outside this release.
- Maintained by MitDog. Issues and test reports welcome; support isn't guaranteed.

## Safety and legal notice

This is homebrew software for a console you own. It may destabilise the console or require recovery;
use at your own risk. Do not redistribute proprietary firmware, keys or third-party images. See
`LICENSE`, `THIRD_PARTY.md` and `CREDITS.md`.
