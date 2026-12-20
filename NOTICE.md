# NOTICE

This repository is a source-only community release of a completed personal research project.

It includes source derived from the upstream **ps5-linux-loader** project and the Cr0wTom Rest v1.0 firmware-2.50 branch (upstream commit `b50bf8b0`), distributed under the GNU General Public License v3. Copyright and attribution remain with the upstream authors and contributors listed in `CREDITS.md`.

The verified native-HDMI source change attributable to this release is limited to `src/shellcode_kernel_0250/boot_linux.c` and the public source-only documentation. The working source tree also contains an earlier firmware-2.50 research layer associated with Timmy + ChatGPT collaborative work (headless Linux boot, rest-mode/manual-wait behavior, and SSH-connected Linux operation); the archived snapshots do not establish per-file authorship, and those changes are not attributed to Cr0wTom. All code is provided under GPLv3, matching the upstream loader. See `docs/SOURCE_PROVENANCE.md` for the audit.

This repository claims **no ownership** of the foundational community work. Our claim is limited to completing the firmware-2.50 Linux implementation with working native HDMI output, the USB stability fix, and the initrd size support.

No proprietary firmware, BIOS/VBIOS blobs, encryption key material, credentials, or restricted third-party files are included. The Wi-Fi firmware file (`lib/nxp/pcieuartiw620_combo_v1.bin`) and the Bazzite Deck image are supplied/linked by the user and are **not redistributed** here. Upstream projects that are not redistributed remain under their own licenses; see `THIRD_PARTY.md`.

No prebuilt binary or release archive is distributed in this repository; the exact console-tested ELF and its checksum are retained in a private archive outside it.

Maintained by MitDog. Issues and test reports welcome; support isn't guaranteed. The source-only release is provided as-is, without warranty.
