# PS5 Linux Firmware 2.50 — Native HDMI Output

**Community source-only release of a completed personal research project.**
This repository contains the source for the verified firmware-2.50 `ps5-linux` loader with the wake-stage display-converter bring-up that enables native HDMI output. It is distributed as source only; no prebuilt ELF binary is provided. It builds on the community `ps5-linux` / `ps5-linux-loader` work and is **not affiliated with Sony Interactive Entertainment**.

> **Status:** completed personal research project, contributed to the community.
> **No ongoing development, maintenance, technical support or future updates are promised.**
> **Verified on our hardware only** — five consecutive boots and a fresh USB image produced native HDMI output. This is not a universal-compatibility claim and is not claimed as an independently verified world first.

## What this release is

The upstream firmware-2.50 Linux loader boots the kernel and trains the DisplayPort link, but the display bridge/converter was not brought up. The upstream firmware-11.xx loader performs an explicit converter sequence before Linux handoff; the firmware-2.50 path did not.

This release adds that converter bring-up to the firmware-2.50 wake kernel stage, using only measured constants and the existing firmware-2.50 functions. It does **not** use a display configuration file, override, toggle, or MMIO sweep.

The completed implementation was verified by the project owner on a firmware-2.50 console: **HDMI output is present across five consecutive boots and after a fresh USB installation with a new Linux image.** The exact console-tested ELF and its checksum are retained in a private archive outside this public repository; no prebuilt binary is distributed here.

## Repository layout

```text
README.md                 this file
LICENSE                   GNU GPL v3
CREDITS.md                upstream and release-team attribution
THIRD_PARTY.md            included/not-included upstream components and licenses
CONTRIBUTING.md           community contribution guidance
CHANGELOG.md              release history
docs/
  BUILD.md                build instructions
  INSTALL.md              installation and test procedure
  RESEARCH.md             public-safe display bring-up notes
  KNOWN_LIMITATIONS.md    known limitations and workaround
  TEST_RESULTS.md         verified test record
  UPSTREAM_README.md      upstream ps5-linux README for reference
  SOURCE_PROVENANCE.md    source layers and attribution limits
src/                      loader source tree; build output under src/bin is not tracked
```

## Supported firmware

- **PS5 firmware 2.50 only** (the Cr0wTom Rest v1.0 FW 2.50 branch).
- The upstream loader describes support for other firmwares; this release is specifically the verified firmware-2.50 Linux + native-HDMI result.
- Tested on one owner console and one HDMI display path. Do not assume compatibility with every console, monitor, capture device or firmware revision.

## Requirements

- A PS5 on firmware 2.50 with the community jailbreak/HEN workflow you already use.
- A Linux USB image (see the upstream `ps5-linux-image` project).
- USB keyboard/mouse.
- PS5 Rest Mode configured to supply power to USB ports.
- HDMI Device Link disabled.
- A build host with the upstream `ps5-payload-sdk`; this is a source-only release, so you build the loader yourself.

This repository does not include exploit-delivery code, firmware, BIOS/VBIOS images, encryption keys, or a Linux distribution image. It distributes the loader source only; no prebuilt payload binary is included.

## Quick start

1. Build the loader from the source in `src/` (see Build and `docs/BUILD.md`).
2. Send the locally built `src/bin/ps5-linux-loader.elf` with your existing FW 2.50 payload workflow, for example:
   ```bash
   socat -t 99999999 - TCP:$PS5IP:9021 < src/bin/ps5-linux-loader.elf
   ```
3. Wait for the orange LED to stop blinking and become static (Rest Mode). Only then press the power button to boot Linux.
4. If Linux boots, the LED should turn white. The verified result includes native HDMI output.
5. If HDMI is still black, check `docs/INSTALL.md` and `docs/KNOWN_LIMITATIONS.md` before assuming a loader issue.

See `docs/INSTALL.md` for the full procedure and safety notes.

## Build

The source is in `src/`. The upstream build uses the PS5 payload SDK:

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
cd src
make
```

The build creates `src/bin/ps5-linux-loader.elf`. This repository does not distribute a prebuilt ELF or a published checksum; the exact console-tested ELF and its checksum are retained in a private archive outside the repository. See `docs/BUILD.md`.

## What changed

Source comparison against the working firmware-2.50 baseline identifies one modified source file:

- `src/shellcode_kernel_0250/boot_linux.c`

Added:

- A constants-only `test1_converter_bringup()` call after the VBIOS copy in `prepare_linux_0250()`.
- Firmware-2.50 transmitter-control call at `KT + 0xAD6770` with command `0x4C` and 16-byte v1_6 parameters.
- Firmware-2.50 `mp3_initialize` at `KT + 0x90B870`.
- Firmware-2.50 `mp3_invoke` at `KT + 0x90A6F0` for commands 21 and 22.
- A state/blob safety gate (`KT + 0x8264518 == KT + 0x8264530`, blob magic `55 AA`) before any transmitter call.
- UART markers for diagnostics.

The source-only documentation and repository metadata are new; the verified working implementation was not otherwise modified. No prebuilt binary or release archive is distributed. This comparison is relative to the verified working baseline; the baseline itself contains earlier firmware-2.50 research work described below. See `docs/RESEARCH.md`, `CREDITS.md`, and `docs/SOURCE_PROVENANCE.md` for details and attribution.

## Source provenance and attribution limits

This release is built on Cr0wTom's pristine `ps5-linux-loader` upstream at commit `b50bf8b02da9d0a6de1b03fc4de0a623d1d938f4` (GPLv3). The working source tree contains historical layers in addition to that upstream baseline:

- **Upstream community baseline:** Cr0wTom's pinned commit. This project claims no ownership of it.
- **Earlier firmware-2.50 research layer:** the `clean-fw250-offset` reference tree adds one correction in `source/offsets.c` (`FUN_SMP_NO_RENDEVOUS_BARRIER`, `0x9F0650` → `0x26EAE8`). The working `manual-wait` baseline extends that layer across loader/kernel/HV source files. Project records associate this work with Timmy + ChatGPT research on firmware-2.50 headless Linux boot, rest-mode/manual-wait behavior, and SSH-connected Linux operation. The archived snapshots do not carry per-change author metadata, so exact file-level authorship of this intermediate layer cannot be conclusively established. These changes are not attributed to Cr0wTom.
- **Diagnostic snapshots:** earlier `diagnostic-*` source-only trees are not included in this public release.
- **Oracle final HDMI correction:** the only source change relative to the working baseline is `src/shellcode_kernel_0250/boot_linux.c`.

SSH connectivity is delivered by the separate Linux image/userspace, which this loader repository does not redistribute; SSH-specific source attribution cannot be established here.

The exact console-tested ELF and its checksum are retained in a private archive outside this repository; no prebuilt binary is distributed. See [`docs/SOURCE_PROVENANCE.md`](docs/SOURCE_PROVENANCE.md) for the full file-by-file audit.

## Known limitations

**Automatic idle/suspend display restoration:** after Linux enters automatic idle/suspend, the television responds to keyboard/mouse activity, but the Linux desktop does not become visible again. The underlying cause has not been established. This limitation is not a release blocker; community developers are welcome to investigate it independently.

Recommended workaround:

- Disable automatic suspend.
- Set screen blanking to **Never**.

Other upstream limitations and monitor notes are documented in `docs/KNOWN_LIMITATIONS.md`.

## License and attribution

- The loader source code is distributed under **GNU General Public License v3** (see `LICENSE`), inherited from the upstream `ps5-linux-loader` project. Our modifications are also provided under GPLv3. No prebuilt binary or release archive is distributed in this repository.
- Upstream projects and contributors are credited in `CREDITS.md`; third-party components and their status are summarized in `THIRD_PARTY.md`.
- This repository claims no ownership of the foundational community work. Our claim is limited to completing the firmware-2.50 Linux implementation with working native HDMI output.
- The working source tree also contains an earlier firmware-2.50 research layer described in `docs/SOURCE_PROVENANCE.md`; exact file-level authorship of that intermediate layer cannot be conclusively established from the archived snapshots and it is not attributed to Cr0wTom.
- No proprietary firmware, BIOS/VBIOS image, encryption keys, credentials, or restricted third-party material is included.

## Contributing

Community members are welcome to fork, modify and independently maintain this project under GPLv3. Please read `CONTRIBUTING.md`. There is no promised support, maintenance or update schedule.

## Safety and legal notice

This is homebrew software for PlayStation consoles. Use it only on hardware you own and understand. It can cause instability, data loss, or require recovery of the console or USB media. The repository is provided without warranty. Sony, PlayStation, and related marks are the property of their respective owners.
