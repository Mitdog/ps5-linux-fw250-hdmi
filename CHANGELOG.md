# Changelog

## v2.2.0 — 2026-12-19

**2 GB graphics memory on firmware 2.50; tested on Bazzite (Run 26).**

This release raises the graphics-memory ceiling from 1 GiB to 2 GiB. The loader accepts
`vram.txt` values from 16 MiB to 2 GiB (`0x04000000`–`0x80000000`, 16 MiB-aligned). The 512 MiB
default is unchanged when there is no `vram.txt` file.

### Added
- **2 GB graphics memory:** the userland VRAM check (`src/source/loader_0250.c`) and the HV-stage
  check (`src/shellcode_hv_0250/boot_linux.c`) now accept up to `0x80000000`; the lower bound
  (16 MiB) and the 16 MiB alignment requirement are unchanged.
- Documentation updated for the 2 GB range, Run 26 and the `vram.txt` default.

### Verified (owner-measured)
- **Run 26 (Bazzite, 2026-12-19):** booted at **2048 MB VRAM**; full **6-test USB battery: all
  pass**; **209 streams, ~679 GB, 0 USB errors**; memory layout unchanged from v2.1.
- Wi-Fi did not start on Bazzite in Run 26; this is a known Bazzite issue, not the loader.

### Untested
- **Game at 2 GB and Ubuntu at 2 GB:** not tested yet (only Bazzite at 2 GB was tested).

### Changed source files
- `src/source/loader_0250.c` — VRAM upper bound raised to `0x80000000`
- `src/shellcode_hv_0250/boot_linux.c` — HV VRAM upper bound raised to `0x80000000`

Generated shellcode headers and build outputs are not source files and are not distributed.

## v2.1.0 — 2026-12-19

**Source cleanup release: research-layer diagnostic code removed; functional behaviour unchanged.**

This release removes the debugging code added during the firmware-2.50 research and experiment
period. Every functional change is kept: the HDMI converter bring-up, the USB low-RAM/E820 fix,
the 256 MiB initrd support and the 120 B kernel-stage ABI. Console and terminal output are
unchanged: one success notification, error notifications only on failure, and the short summary.

### Removed
- Verbose logging (`LOG_VERBOSE`, `FW250_VERBOSE`) and all verbose statements.
- USB result-report telemetry (`marker_usb_event` and the `cr0wtom-rest-v1-0` report file). The USB
  writability preflight is kept as a safety gate, with a neutral fixed check file and no report content.
- Research-layer wake-stage UART diagnostics (`[T1:*]`, `[K25:PREP*]`, `[K25:COPY*]`), the
  `[FW250-HV]` traces and the userland iommu print diagnostics.
- Cr0wTom experiment labels from strings and comments (`[CR0W-REST-V1]`, `[FW250-...]`).
- Cr0wTom's original upstream UART markers (`[K25:04]`, `[P25:*]`, `[H25:*]`) are kept unchanged.

### Unchanged (functional)
- E820 low-RAM reserve (USB fix), 256 MiB per-file initrd limit with 287.93 MiB cave capacity,
  120 B kernel-stage ABI, HDMI converter bring-up constants, every error notification, the USB
  preflight gate, the ready box, and Cr0wTom's other firmware paths (0304/0506/0607).

### Changed source files (cleanup)
- `src/source/main.c`, `src/include/utils.h`, `src/include/config.h`, `src/include/config_0250.h`
- `src/source/hv_defeat_0250.c`, `src/source/gpu.c`, `src/source/gpu_dma_0250.c`,
  `src/source/loader.c`, `src/source/loader_0250.c`, `src/source/fw250_early_resume.c`,
  `src/source/firmware.c`, `src/source/prepare_resume.c`, `src/source/utils.c`
- `src/shellcode_kernel_0250/boot_linux.c` (research UART markers only; converter bring-up kept)

### Verified (owner-measured)

- Boot runs 24 and 25: one notification box on screen and the Bazzite image loads.

Generated shellcode headers and build outputs are not source files and are not distributed.

## v2.0.0 — 2026-12-18

**PS5 Linux Loader — Firmware 2.50 (general release): native HDMI output, USB stability fix, and larger initrd support.**

This release turns the former HDMI-specific community release into a general firmware-2.50
Linux loader release. It keeps the native HDMI wake-stage bring-up and adds the USB low-RAM fix
and the initrd size change.

### Added

- **USB low-RAM fix** in `src/shellcode_hv_0250/boot_linux.c`: the loader E820 now keeps
  `0x00100000–0x00ffffff` (1–16 MB) as System RAM and reserves `0x01000000–0x03fffffff`
  (16 MB–1 GB), matching the retail firmware layout. The `memmap=` boot-line workaround is no
  longer needed. See `docs/USB_LOW_RAM_FIX.md`.
- **Initrd size change**: per-file page-list cap raised from 2048 entries (32 MiB) to 16384
  entries (256 MiB) using a directory page plus up to 8 list pages; combined cave capacity raised
  from 255.93 MiB to 287.93 MiB. See `docs/INITRD_SIZE.md`.
- Documentation: `docs/USB_LOW_RAM_FIX.md` and `docs/INITRD_SIZE.md`.
- **Loader output:** one success notification ("Mitdog 2.50 Linux Loader — ready. Put the PS5 in Rest Mode."); error notifications only on failure; concise terminal summary with the graphics memory size used; diagnostic code (v2.1.0 later removed it entirely).

### Changed source files

- `src/shellcode_hv_0250/boot_linux.c` — E820 low-RAM window (USB fix)
- `src/include/config_0250.h` — page-list caps, hv stack base
- `src/shellcode_hv_0250/main.c` — hv stack literal
- `src/source/loader_0250.c` — per-file clean-exit guard, mapping diagnostics
- `src/source/fw250_early_resume.c` — directory page + list pages
- `src/shellcode_kernel_0250/main.c` — directory→list page walk, file-page cap
- `src/shellcode_kernel_0250/boot_linux.c` — directory→list page walk in copy path

Generated shellcode headers and build outputs are not source files and are not distributed.

### Changed documentation and repository metadata

- `README.md` rewritten as a general firmware-2.50 release ("PS5 Linux Loader — Firmware 2.50"),
  with the new status line and the AI disclosure line.
- `docs/TEST_RESULTS.md`, `docs/KNOWN_LIMITATIONS.md`, `docs/INSTALL.md`, `docs/BUILD.md`,
  `docs/RESEARCH.md`, `docs/SOURCE_PROVENANCE.md`, `CREDITS.md`, `THIRD_PARTY.md`, `NOTICE.md`,
  `CONTRIBUTING.md` updated for this release.

### Verified (owner-measured, retail original PS5, firmware 2.50)

- **HDMI:** 1080p60 output works (five consecutive boots; fresh USB image).
- **USB:** 6-test USB battery, including a cold boot and the old crash pattern — all pass;
  no `memmap=` on the boot line; 82,631 probe samples; 0 host-controller errors (Run 23,
  2026-12-17).
- **initrd:** old loader booted 26.5 MB and 27.2 MB and stopped at 50.7 MB and 110 MB at
  `[FW250-FETCH] mapping`; the new loader boots a 110 MB initrd (Bazzite Deck v3.5.10,
  kernel 7.3.9) with 0 USB errors.

### Untested / known limitations

- 4K at 60 Hz: black screen on some TVs; HDMI chip driver does not recover. Use 1080p
  (`amdgpu.force_1080p=1`).
- Display does not return after automatic suspend; disable automatic suspend and screen blanking.
- Some Wi-Fi networks are invisible; the cause is in the closed Wi-Fi chip firmware, not the loader.
- The 2.50 loader cannot extract the Wi-Fi firmware; the user copies
  `lib/nxp/pcieuartiw620_combo_v1.bin` onto the USB boot partition.
- 2 GB graphics memory (`vram.txt` `0x80000000`): **untested**.
- Ubuntu image on the release loader: **untested since the initrd change**.
- USB battery on the release loader: **not yet run**.

### Status

Maintained by MitDog. Issues and test reports welcome; support isn't guaranteed.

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
  - `transmitter_control` call at `KT + 0xAD6770` with command `0x4C` and the 16-byte v1_6 parameter layout.
  - `mp3_initialize` call at `KT + 0x90B870`.
  - `mp3_invoke` calls at `KT + 0x90A6F0` for commands 21 and 22.
  - State/blob safety gate (`KT + 0x8264518 == KT + 0x8264530`, blob magic `55 AA`) before any transmitter call.
  - UART diagnostic markers.
- Public documentation: build, installation, research notes, known limitations, test results, attribution, and third-party licensing status.

### Verified

- Five consecutive boots produced native HDMI output.
- A fresh USB stick with a brand-new Linux image booted with HDMI output.
- Tested on a single firmware-2.50 console and one display path; not a universal-compatibility claim and not an independently verified world first.

### Known limitation

- After Linux enters automatic idle/suspend, the television responds to keyboard/mouse activity but the Linux desktop does not become visible again. The underlying cause has not been established. Workaround: disable automatic suspend and set screen blanking to **Never**.

### Status

Completed personal research project contributed to the community as a source-only distribution. No ongoing development, maintenance, technical support or future updates are promised.
