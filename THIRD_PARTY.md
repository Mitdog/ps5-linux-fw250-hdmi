# Third-Party Components and Licensing Status

This repository is a community release built on the PlayStation homebrew ecosystem. The included loader source derives from the upstream `ps5-linux-loader` project and its Cr0wTom Rest v1.0 firmware-2.50 branch.

## Included and redistributed

| Component | Status | License / notice |
|---|---|---|
| `ps5-linux-loader` / Cr0wTom Rest v1.0 FW 2.50 branch (upstream commit `b50bf8b0`) | Included as source in `src/`; no prebuilt binary is distributed | **GNU GPL v3**; full text in `LICENSE` |
| Our firmware-2.50 changes: HDMI converter bring-up (v1.0.0, `src/shellcode_kernel_0250/boot_linux.c`), USB low-RAM/E820 fix (v2.0.0, `src/shellcode_hv_0250/boot_linux.c`), initrd size change (v2.0.0, `src/include/config_0250.h`, `src/shellcode_hv_0250/main.c`, `src/source/loader_0250.c`, `src/source/fw250_early_resume.c`, `src/shellcode_kernel_0250/main.c`, `src/shellcode_kernel_0250/boot_linux.c`) | Included as source only; no prebuilt binary is distributed | Provided under **GNU GPL v3**, matching the upstream loader |
| Earlier firmware-2.50 project research layer (`clean-fw250-offset` + `manual-wait` baseline) | Included as source in `src/`; associated with Timmy + ChatGPT headless-boot/rest-mode/SSH-era research; exact per-file authorship not conclusively established from archived snapshots | Provided under **GNU GPL v3**, matching the upstream loader; not upstream Cr0wTom code |
| Source-only documentation and repository metadata | Included | Provided under **GNU GPL v3** to match the code |

The included source is distributed under GPLv3. No prebuilt binary or release archive is distributed in this repository. If you build and redistribute a binary from this source, you must comply with GPLv3, including providing the corresponding source and preserving the license notices.

## Source-provenance clarification

The pristine upstream baseline is Cr0wTom `ps5-linux-loader` commit `b50bf8b02da9d0a6de1b03fc4de0a623d1d938f4`. The working source tree additionally contains the earlier firmware-2.50 research layer described above. Archived snapshots do not establish exact file-level authorship for that intermediate layer, and it is not attributed to Cr0wTom. The only source change attributable to Oracle's final HDMI correction is `src/shellcode_kernel_0250/boot_linux.c`. See `docs/SOURCE_PROVENANCE.md`.

## Referenced or required, but NOT redistributed

These upstream projects are referenced in documentation, were used to build/test the loader, or influenced the ecosystem, but their code/images are **not included** in this repository. They remain under their own upstream licenses:

| Project | Role | Not included |
|---|---|---|
| `ps5-payload-sdk` (john-tornblom / ps5-payload-dev) | Build toolchain/SDK used to compile the loader | SDK binaries and source are not redistributed; install from upstream |
| `ps5-linux-patches` | Linux kernel patches and driver work referenced by the upstream project | Not redistributed; kernel images/packages are separate |
| `ps5-linux-tools` | User-facing PS5 Linux tools referenced by the upstream project | Not redistributed |
| `ps5-linux-image` (resulknad) | Linux USB image project referenced for installation | No Linux image is included; obtain/build separately |
| `ps5-bazzite-deck` (VivaLaVent) | Supported Bazzite Deck image for PS5; linked in the README | **Not redistributed**; download from the upstream project and follow its license |
| `prosperous` (fail0verflow) | Foundational HV/exploit research credited by upstream | Not redistributed |
| flatz HV exploit and cragson ps5-hen implementation | Foundational HV research credited by upstream | Not redistributed as separate components |
| rmuxnet PS5 Ethernet driver | Upstream driver contribution credited by upstream | Not redistributed |
| Linux kernel, Ubuntu image and AMD/HDMI driver stack | Operating system environment | Not redistributed |
| PS5 firmware, BIOS/VBIOS blob, encryption keys and keyseeds | Proprietary/restricted material | Not included; see exclusions below |

The upstream project's own license and notices govern any redistribution of those separate projects. Consult each upstream repository before redistributing its files.

## Explicit exclusions

The public repository intentionally does **not** include:

- PS5 firmware images, kernel text dumps, preHEN dumps, BIOS/VBIOS blobs, or proprietary firmware/data.
- Encryption keys, keyseeds, authentication tokens, SSH keys, credentials, console serial numbers, IP addresses, or private logs.
- Unverified test ELFs, probe payloads, baseline trees, build objects, or private research archives.
- Restricted third-party binaries or files that cannot be redistributed under the included GPLv3 license.
- Wi-Fi firmware (`lib/nxp/pcieuartiw620_combo_v1.bin`): the user copies it onto the USB boot partition; it is not redistributed here.
- Linux distribution images, including the Bazzite Deck image: linked where supported, never redistributed.

No compiled artifact or release archive is included in the public repository. The verified console-tested ELF and its checksum are retained in a private archive outside it.

## Attribution

See `CREDITS.md` for the upstream contributors and the release team. Our claim is limited to completing the firmware-2.50 Linux implementation with working native HDMI output; we claim no ownership of the foundational community work.
