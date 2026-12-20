# Credits and Attribution

This source-only release is a community contribution built on the PlayStation homebrew community's foundational work. The project team claims **no ownership** of that foundational work. Our specific claim is limited to completing the firmware-2.50 Linux implementation with working native HDMI output, the USB stability fix, and the initrd size change.

The loader source also contains an earlier firmware-2.50 research layer in addition to the pristine upstream baseline; attribution for that intermediate layer is limited below and in `docs/SOURCE_PROVENANCE.md`.

## Upstream foundations

These projects and contributors made the firmware-2.50 Linux loader and the surrounding ecosystem possible. The included loader source derives from the upstream `ps5-linux-loader` project and the Cr0wTom Rest v1.0 firmware-2.50 branch (upstream commit `b50bf8b0`).

- **[theflow](https://github.com/TheOfficialFloW)** — [ps5-linux-loader](https://github.com/ps5-linux/ps5-linux-loader), [ps5-linux-patches](https://github.com/ps5-linux/ps5-linux-patches), [ps5-linux-tools](https://github.com/ps5-linux/ps5-linux-tools)
- **[c0w](https://github.com/c0w-ar)** — [ps5-linux-loader](https://github.com/ps5-linux/ps5-linux-loader); Cr0wTom Rest v1.0 firmware-2.50 branch
- **[resulknad](https://github.com/resulknad)** — [ps5-linux-image](https://github.com/ps5-linux/ps5-linux-image)
- **[rmuxnet](https://github.com/rmuxnet)** — PS5 Ethernet driver ([upstream commit](https://github.com/ps5-linux/ps5-linux-patches/commit/643e214d7bd37f292045fc0dbb821e421f7a3e47))
- **[fail0verflow](https://github.com/fail0verflow)** — [prosperous](https://github.com/fail0verflow/prosperous)
- **[flatz](https://github.com/flatz)** — [HV exploit](https://gist.github.com/flatz/620ddda6d64acca6d1c990dc3080ac0e)
- **[cragson](https://github.com/cragson)** — [HV exploit implementation](https://github.com/cragson/ps5-hen)
- **[john-tornblom](https://github.com/john-tornblom)** — [PS5 payload SDK](https://github.com/ps5-payload-dev/sdk)
- **[echostretch](https://github.com/echostretch)** — offsets and testing
- **[kirathenotebook](https://github.com/kirathenotebook)** — beta testing and README contribution
- **15432** — BC-250 testing

### Community acknowledgement

The PlayStation homebrew community as a whole — including contributors who are not individually identified here — made this work possible. Their reverse-engineering notes, tooling, testing, documentation, and willingness to share findings are the foundation of this release.

## This release team

- **Timmy** — project owner; hardware access and validation; five consecutive HDMI boot tests and a fresh USB image test; the Run 23 USB battery (82,631 probe samples, 0 host-controller errors); the 110 MB initrd boot; the Run 26 2 GB VRAM USB battery (209 streams, ~679 GB, 0 USB errors); release direction, 2 GB VRAM direction and editorial review.
- **Oracle** — AI engineering assistant (**not a person**): reverse engineering and implementation; firmware-2.50 HDMI root-cause analysis and constants-only wake-stage converter bring-up; the USB low-RAM/E820 fix; the initrd size change; the 2 GB VRAM ceiling change; offline build, artifact verification, provenance audit, and repository documentation/packaging.
- **ChatGPT** — AI engineering assistant: engineering assistance, analysis review, and documentation support.
- **Claude** — AI engineering assistant: engineering assistance, analysis review, and documentation support.

## Source comparison and modification scope

The release source was compared against the verified working firmware-2.50 baseline. This comparison is relative to that baseline, not to pristine upstream; the baseline itself contains the earlier research layer described below:

- v1.0.0 added the constants-only HDMI converter bring-up in `src/shellcode_kernel_0250/boot_linux.c` (call after the VBIOS copy in `prepare_linux_0250()`, state/blob safety gate).
- v2.1.0 removed the research-layer diagnostic code from the source (verbose logging, USB result
  telemetry, research UART markers); functional behaviour is unchanged (see §7 of `docs/SOURCE_PROVENANCE.md`).
- v2.2.0 raised the graphics-memory ceiling to 2 GiB (`0x80000000`) in `src/source/loader_0250.c`
  and `src/shellcode_hv_0250/boot_linux.c`; the 512 MiB default is unchanged. Tested on Bazzite at
  2048 MB VRAM (Run 26).
- v2.0.0 added the USB low-RAM fix (`src/shellcode_hv_0250/boot_linux.c`) and the initrd size change (`src/include/config_0250.h`, `src/shellcode_hv_0250/main.c`, `src/source/loader_0250.c`, `src/source/fw250_early_resume.c`, `src/shellcode_kernel_0250/main.c`, `src/shellcode_kernel_0250/boot_linux.c`).
- The source-only documentation and repository metadata are new. No prebuilt binary, published checksum file, or release archive is distributed in this repository.
- The verified working implementation and its measured constants were preserved without further engineering changes by v2.1.0, which removed diagnostic code only. The exact console-tested ELF and checksum are retained in a private archive.

The exact console-tested ELF and checksum are retained in a private local archive outside this public repository; no prebuilt binary is distributed here.

## Source provenance and attribution limits

- **Upstream community baseline (not our work):** Cr0wTom `ps5-linux-loader`, pristine commit `b50bf8b02da9d0a6de1b03fc4de0a623d1d938f4` ("Add firmware 2.50 support"), GPLv3. No ownership is claimed.
- **Clean FW2.50 offset correction:** the `clean-fw250-offset` reference tree differs from pristine only in `source/offsets.c`, changing `FUN_SMP_NO_RENDEVOUS_BARRIER` from `0x9F0650` to `0x26EAE8`.
- **Earlier firmware-2.50 research layer (Timmy + ChatGPT period):** the working `manual-wait` baseline differs from `clean-fw250-offset` across loader/kernel/HV and build/source files. Project records associate this layer with earlier collaborative research on headless Linux boot, rest-mode/manual-wait behavior, and SSH-connected Linux operation. The exact file-level authorship of these intermediate changes cannot be conclusively established from the archived snapshots, and they are not attributed to Cr0wTom.
- **Diagnostic snapshots:** earlier `diagnostic-*` source-only snapshots are not included in the public repository and are not individually attributed.
- **Oracle final native-HDMI correction:** the only source change relative to the working baseline is `src/shellcode_kernel_0250/boot_linux.c`.

SSH connectivity is delivered by the separate Linux image/userspace, not by this loader repository; SSH-specific source attribution cannot be established here. See `docs/SOURCE_PROVENANCE.md` for the full audit.

## Licensing status

- The included loader source is distributed under **GNU General Public License v3** (`LICENSE`), inherited from the upstream `ps5-linux-loader` project. The release team's modifications are also provided under GPLv3. No prebuilt binary or release archive is distributed in this repository.
- Upstream projects that are not redistributed remain under their own upstream licenses; see `THIRD_PARTY.md`.
- No proprietary firmware, BIOS/VBIOS image, encryption keys, credentials, or restricted third-party material is included in this repository.

## Support status

Maintained by MitDog. Issues and test reports welcome; support isn't guaranteed.
