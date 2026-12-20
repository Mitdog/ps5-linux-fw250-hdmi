# Known Limitations and Workarounds

This release works on firmware 2.50 with the owner-measured results in `TEST_RESULTS.md`, but it is
not a complete or universal solution. The following items are known limitations; anything labelled
**untested** has not been tested at all.

## Display

### 4K at 60 Hz

4K at 60 Hz gives a **black screen on some TVs**, and the HDMI chip driver does not recover from it.
Use 1080p instead:

- 1080p works (verified).
- Workaround: boot with `amdgpu.force_1080p=1` (on the boot line / cmdline) to force 1080p.

### Display does not return after automatic suspend

After Linux enters automatic idle/suspend, the television responds to keyboard and mouse activity, but
the Linux desktop does not become visible again.

**Workaround:**

- Disable automatic suspend.
- Set screen blanking to **Never**.

These settings avoid triggering the path; they do not fix the underlying issue.

## Wi-Fi

### Some Wi-Fi networks are invisible

Some Wi-Fi networks are invisible to the console. The cause is in the **closed Wi-Fi chip firmware**,
not in the loader. Nothing in this release fixes that.

### Wi-Fi does not start on Bazzite

Wi-Fi did not start on the Bazzite image in Run 26. This is a known Bazzite issue, not the loader.

### The loader cannot extract the Wi-Fi firmware

The 2.50 loader cannot extract the Wi-Fi firmware, so the user must copy it onto the USB boot partition:

1. Copy `lib/nxp/pcieuartiw620_combo_v1.bin` to the USB boot partition, inside `lib/nxp/`.
2. Keep the layout next to the other boot files: `bzImage`, `initrd.img`, `cmdline.txt`, `vram.txt`,
   `lib/nxp/pcieuartiw620_combo_v1.bin`.
3. See `docs/INSTALL.md` for the full USB boot partition layout.

## Graphics memory

- **2 GB graphics memory** (`vram.txt` value `0x80000000`): **accepted and tested** on firmware 2.50 —
  Bazzite booted at 2048 MB VRAM (Run 26). Accepted range is `0x04000000`–`0x80000000` (16 MiB–2 GiB,
  16 MiB-aligned); without `vram.txt` the default is 512 MiB.
- Only **Bazzite at 2 GB** has been tested; **game at 2 GB and Ubuntu at 2 GB are not tested yet**.

## Untested loader/image combinations

- **Ubuntu image on the release loader**: **untested since the initrd change**.
- **Game at 2 GB and Ubuntu at 2 GB:** **not tested yet**.
- **USB battery on the release loader (Bazzite at 2 GB):** **tested in Run 26** — all pass (209 streams, ~679 GB, 0 USB errors).

## Upstream and hardware limitations

The upstream `ps5-linux` ecosystem documents display and platform limitations that still apply:

- Some monitors and capture devices show a black screen; monitor compatibility varies.
- HDMI audio may not work on some monitors.
- 1440p and 2160p video output may not work on some monitors.
- The screen saver/screen-blanking behaviour has upstream bugs.
- Standby/resume is not supported as a general feature.
- Monitor hot-swapping may not update resolution automatically.
- M.2 SSD support depends on firmware/model and has upstream restrictions.
- Only firmware 2.50 is targeted by this release.

See `docs/UPSTREAM_README.md` for upstream guidance that predates this release.

## Verification scope

Verified on one owner console and one display path: five consecutive HDMI boots and a fresh USB image;
a USB battery (Run 23) with 82,631 probe samples and 0 host-controller errors; a 110 MB initrd boot; Run 26: Bazzite at 2048 MB VRAM, full 6-test USB battery all pass (209 streams, ~679 GB, 0 USB errors).
This is not a universal-compatibility claim.

## Support status

Maintained by MitDog. Issues and test reports welcome; support isn't guaranteed.
