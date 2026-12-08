# Installation and Test Procedure

This repository is a source-only release of the FW 2.50 `ps5-linux` loader with the native-HDMI wake-stage bring-up. It contains the loader source and build instructions; no prebuilt payload binary is distributed. It does **not** ship a Linux distribution image, a jailbreak/HEN, firmware, BIOS/VBIOS data, keys, or exploit-delivery code.

## Before you begin

- Use a PS5 you own and can recover.
- Confirm the console is on **firmware 2.50**.
- Have a USB Linux image prepared (the upstream `ps5-linux-image` project is the reference).
- Have a USB keyboard/mouse available.
- A build host with the upstream `ps5-payload-sdk`; build the loader from source before running it.
- Back up anything important. Homebrew boot flows can fail, reboot, or require recovery.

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

## Prepare the USB image

Use the upstream `ps5-linux-image` project to download or build a compatible image. Flash it to a USB drive with a normal image writer (`dd`, Etcher, etc.). This repository does not include or redistribute the image.

The upstream loader documentation describes the expected Linux boot flow. Only the loader source in this repository is the release-specific component.

## Run the loader

1. Build the loader from source (see `docs/BUILD.md`):
   ```bash
   export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
   cd src
   make
   ```
   This produces the locally built `src/bin/ps5-linux-loader.elf`.
2. Boot the console with your existing firmware-2.50 jailbreak/HEN workflow and start the payload listener.
3. Send the locally built ELF:
   ```bash
   socat -t 99999999 - TCP:$PS5IP:9021 < src/bin/ps5-linux-loader.elf
   ```
   Use your own `$PS5IP`; do not hard-code an address from another setup.
4. Wait for the orange LED to stop blinking and become static (Rest Mode). Do not press the power button before the LED is static.
5. Press the power button to boot Linux. If the Linux boot succeeds, the LED should turn white.
6. With the verified hardware, native HDMI output is present after boot.

If the LED is white but HDMI is still black, check the monitor, resolution, and HDMI settings first; see `KNOWN_LIMITATIONS.md`. Some monitors and capture devices do not work, and upstream workarounds may be required.

## Verified test record

The project owner tested an owner-built ELF from this source on a firmware-2.50 console:

- **Five consecutive boots** produced native HDMI output.
- A **fresh USB stick with a brand-new Linux image** also booted with HDMI output.
- The exact console-tested ELF and its checksum are retained in a private archive outside this public repository; no prebuilt binary is distributed here.

This is a single-console verification. It is not a universal-compatibility claim or an independently verified world first.

## If something fails

- Do not repeatedly re-run a failing payload; power-cycle the console before another attempt.
- Check the known limitations and workarounds.
- Use the upstream `ps5-linux` documentation and community channels for exploit/HEN and Linux-image issues that are outside this release.
- This is a completed community source-only release; no support or update schedule is promised.

## Safety and legal notice

This is homebrew software for a console you own. It may destabilize the console or require recovery; use at your own risk. Do not redistribute proprietary firmware, keys, or third-party images. See `LICENSE`, `THIRD_PARTY.md`, and `CREDITS.md`.
