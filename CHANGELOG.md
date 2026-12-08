# Changelog

## v1.0.0 — 2026-12-07

**Initial community release: PS5 Linux firmware 2.50 with native HDMI output (source-only distribution).**

### Documentation provenance audit

- Added `docs/SOURCE_PROVENANCE.md` documenting the pristine upstream baseline, the clean FW2.50 offset correction, the earlier Timmy + ChatGPT research layer, diagnostic snapshots, and Oracle's final HDMI correction.
- Clarified attribution limits where archived snapshots do not establish per-file authorship.
- No source code, loader stage, or verified ELF was modified, rebuilt, or replaced during this documentation audit.

### Source-only distribution

- Removed the prebuilt release ELF, source archive, checksums, and release packaging from the public repository.
- README, INSTALL, BUILD, TEST_RESULTS, RESEARCH, SOURCE_PROVENANCE, CREDITS, THIRD_PARTY, NOTICE, LICENSES, and CONTRIBUTING were updated for source-only distribution.
- The exact console-tested ELF and its checksum are preserved in the private local archive outside the public repository.
- Source code, Makefiles, SDK requirements, build documentation, research documentation, attribution, licensing, verified test results, and known limitations remain.

### Added

- Firmware-2.50 wake-stage display-converter bring-up in
  `src/shellcode_kernel_0250/boot_linux.c`:
  - `transmitter_control` call at `KT + 0xAD6770` with command `0x4C` and
    the 16-byte v1_6 parameter layout.
  - `mp3_initialize` call at `KT + 0x90B870`.
  - `mp3_invoke` calls at `KT + 0x90A6F0` for commands 21 and 22.
  - State/blob safety gate (`KT + 0x8264518 == KT + 0x8264530`,
    blob magic `55 AA`) before any transmitter call.
  - UART diagnostic markers.
- Public documentation: build, installation, research notes, known
  limitations, test results, attribution, and third-party licensing status.

### Verified

- Five consecutive boots produced native HDMI output.
- A fresh USB stick with a brand-new Linux image booted with HDMI output.
- Tested on a single firmware-2.50 console and one display path; not a
  universal-compatibility claim and not an independently verified world first.

### Known limitation

- After Linux enters automatic idle/suspend, the television responds to
  keyboard/mouse activity but the Linux desktop does not become visible again.
  The underlying cause has not been established. Workaround: disable automatic
  suspend and set screen blanking to **Never**.

### Status

Completed personal research project contributed to the community as a source-only distribution. No ongoing development, maintenance, technical support or future updates are promised.
