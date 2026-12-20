# Source Provenance and Attribution Audit

**Date:** 2026-12-07  
**Scope:** Documentation- and distribution-only pre-publication change. No source code or loader stage was modified. The exact console-tested ELF and checksum are retained in a private local archive outside the public repository; the ELF is no longer distributed here.

## 1. Upstream community baseline (not our work)

- Upstream project: Cr0wTom `ps5-linux-loader`.
- Pinned upstream commit: `b50bf8b02da9d0a6de1b03fc4de0a623d1d938f4` ("Add firmware 2.50 support"; `origin/cr0wtom/fw-2.50`).
- License: GNU General Public License v3. The upstream README is preserved at `docs/UPSTREAM_README.md`.
- Reference kit: `/home/timmy/projects/ps5-research-lab/references/ps5-linux-fw250-cr0wtom-v1-0`.
  - `upstream-pristine-git`: the pinned original source checkout; never modified by this kit.
  - `original-unmodified`: a file copy of that pristine source tree with build outputs removed.
- This project claims no ownership of the upstream implementation, documentation, or attribution.

## 2. Clean FW2.50 offset correction

- Reference tree: `clean-fw250-offset` is the pristine source plus the documented single-offset correction only.
- The source-level difference from pristine is limited to `source/offsets.c`:

```diff
-    .FUN_SMP_NO_RENDEVOUS_BARRIER = 0x9F0650,
+    .FUN_SMP_NO_RENDEVOUS_BARRIER = 0x26EAE8,
```

- This is earlier firmware-2.50 research/reference work, not Cr0wTom upstream. The archived kit does not carry per-change author metadata for this layer, so individual authorship cannot be conclusively established from the archive.

## 3. Earlier firmware-2.50 project research layer (Timmy + ChatGPT period)

- Working baseline: `/home/timmy/projects/ps5-research-lab/references/ps5-linux-fw250-cr0wtom-rest-v1-0-manual-wait`.
- File-level comparison against `clean-fw250-offset`:
  - 15 changed paths: `README.md`, `include/gpu.h`, `include/hv_0250.h`, `include/iommu_0250.h`, `shellcode_hv_0250/Makefile`, `shellcode_kernel_0250/Makefile`, `shellcode_kernel_0250/boot_linux.c`, `shellcode_kernel_0250/main.c`, `shellcode_kernel_0250/shellcode_kernel_0250.h` (generated), `shellcode_kernel_0250/shellcode_kernel_args.h`, `source/gpu.c`, `source/hv_defeat_0250.c`, `source/loader_0250.c`, `source/main.c`, `source/prepare_0250.c`.
  - 5 baseline-only paths: `include/fw250_early_resume.h`, `include/gpu_dma_0250.h`, `source/fw250_early_resume.c`, `source/gpu_dma_0250.c`, `tools/check_shellcode_relocations.py`.
  - Clean-only paths: `LICENSE`, `logo.webp`, `source/iommu_0250.c`. `LICENSE` and `logo.webp` are not source files; `source/iommu_0250.c` is absent from the baseline.
- Per project records and the work order, this layer is associated with earlier collaborative research by Timmy + ChatGPT on firmware-2.50 headless Linux boot, rest-mode/manual-wait behavior, and SSH-connected Linux operation.
- **Attribution limitation:** the archived snapshots do not provide per-change git history or author metadata. The exact file-level authorship of these intermediate changes cannot be conclusively established from the archive. They are not attributed to Cr0wTom upstream.
- SSH connectivity is delivered by the separate Linux image/userspace, which is not redistributed in this loader repository. SSH-specific source attribution cannot be established from this repo alone.

## 4. Diagnostic and research snapshots

- The private reference kit contains source-only diagnostic snapshots: `diagnostic-actionnoop-usbtrace`, `diagnostic-fw250`, `diagnostic-io64k`, `diagnostic-kernelproof-usbtrace`, `diagnostic-ktextcb-usbtrace`, `diagnostic-smp16`, `diagnostic-smp16-usbtrace`, and `diagnostic-smpempty-usbtrace`.
- These are not included in the public repository. Their individual authorship, sequence, and purpose cannot be conclusively reconstructed from the archived snapshots.

## 5. Oracle final native-HDMI correction

- Verified test tree: `/games/oracle-gui/workspaces/host/ps5-fw250-test1-2a`.
- Comparison against the manual-wait baseline: the only source change is `shellcode_kernel_0250/boot_linux.c` (13,228 bytes / `9162722965cd...` in the baseline, 17,200 bytes / `f7df89737274...` in the test tree). The generated `shellcode_kernel_0250/shellcode_kernel_0250.h` also changes as a build output, but is not separately authored source.
- The public `src/` tree mirrors the test-tree source files with no content differences; generated headers and the baseline README are omitted from `src/`.
- The change adds a constants-only `test1_converter_bringup()` call after the VBIOS copy in `prepare_linux_0250()`, the state/blob safety gate, the firmware-2.50 `transmitter_control` / `mp3_initialize` / `mp3_invoke` sequence, and UART diagnostics.
- Final native-HDMI correction: **Oracle (AI engineering assistant)**, at Timmy's direction. This produced the owner-verified HDMI output.
- The exact console-tested ELF and its checksum are retained in a private local archive outside this public repository. No compiled binary or source archive is distributed here.
- The private archive also contains the preserved source archive and the original release checksum file. The public repository retains only source, build instructions, documentation, attribution, licensing, verified test results, and known limitations.

## Attribution conclusion

- Foundational loader code and documentation: Cr0wTom upstream and the wider PlayStation homebrew community.
- Firmware-2.50 boot/headless/SSH-era modifications: associated with Timmy + ChatGPT collaborative research; individual file-level authorship is not conclusively established from archived snapshots.
- Final native-HDMI correction: Oracle (AI engineering assistant).
- Repository documentation/distribution: Oracle for Timmy's project.
- No ownership of foundational community work is claimed.

The working source code is unchanged from v2.0.0 except for the v2.1.0 debug-code cleanup (see §7). The verified console-tested ELF and source archive are retained privately; this repository contains no compiled artifacts or release packaging.

## 6. v2.0.0 source changes (2026-12-18)

**Note:** the hashes below are the v2.0.0 values (pre-cleanup); §7 lists the post-cleanup hashes.

**Scope:** source and documentation only; no prebuilt binary, archive or checksum file in the repository.

Source files changed relative to the v1.0.0 source-only tree (commit `86eaaf9` lineage) — the USB
low-RAM/E820 fix and the initrd size change:

| File | Change | sha256 |
|---|---|---|
| `src/shellcode_hv_0250/boot_linux.c` | E820: RAM `0x00100000–0x00ffffff`, RESERVED `0x01000000–0x03fffffff` | `b895458b1edd150382ab75d674c9c8e2441f94e0f1cdcbee889c9ad8481dfd7a` |
| `src/include/config_0250.h` | list-page/file-page caps, hv stack base | `7524cbdda92766ebfae4a823acb14dab0130a46dac49290c56ecf040459c4f48` |
| `src/shellcode_hv_0250/main.c` | hv stack literal `0x112000000` | `8dfd29716e16e54c84f2336d86d7e2a74281f03edec5b9938d1c1e1f9a4f334d` |
| `src/source/loader_0250.c` | 256 MiB per-file clean-exit guard, mapping diagnostics | `5ce2c000135cccce86433b2fa09928137d12e1ace687f643f406f8efee7717cc` |
| `src/source/fw250_early_resume.c` | directory page + up to 8 list pages | `4db43b6a6028839dac6ea413dced3be8cd99f758164c13cafe3934aae0643db9` |
| `src/shellcode_kernel_0250/main.c` | directory→list page walk, file-page cap | `b2cd44a66ac2dbda71e7d369088384fc3819c036e45cf88441444e0cb1fa45d0` |
| `src/shellcode_kernel_0250/boot_linux.c` | directory→list page walk in the copy path | `42d7f183a4fc300af46183b235797a2ce58a74afba10a539795acf6100bd0f2a` |

- Toolchain for the release loader: upstream SDK **v0.45**, serial build. The loader and kernel stage
  changed together (directory-page initrd format); they must ship together. `shellcode_kernel_args`
  ABI unchanged (120 B).
- Documentation changed: `README.md`, `CHANGELOG.md`, `docs/USB_LOW_RAM_FIX.md` (new),
  `docs/INITRD_SIZE.md` (new), `docs/TEST_RESULTS.md`, `docs/KNOWN_LIMITATIONS.md`,
  `docs/INSTALL.md`, `docs/BUILD.md`, `docs/RESEARCH.md`, `CREDITS.md`, `THIRD_PARTY.md`,
  `NOTICE.md`, `CONTRIBUTING.md`.
- Changes to the E820 are attributable to Oracle (AI engineering assistant), at Timmy's direction;
  the initrd size change likewise. Owner-measured hardware tests are listed in `docs/TEST_RESULTS.md`.
- No console-tested ELF, archive or checksum file is distributed in the repository.

## 7. v2.1.0 cleanup (2026-12-19)

Research-layer diagnostics removed from the working source; functional code unchanged.
Changed files and their sha256 after cleanup:

| File | Change | sha256 |
|---|---|---|
| `src/source/main.c` | preflight gate kept, telemetry removed | `60ed17fcead4b11658787d24e243008a0419fe7930ea2282133a351b46042528` |
| `src/include/utils.h` | verbose macro removed | `05074f4dfc6c3a57900cdae6b815a78d6ca76e898b0e85b90a993261d75b69a1` |
| `src/include/config.h` | verbose define removed | `cfee5c771c09e578bf6ae2beaf026cf4bfcb0a68e9f7a24d950bea778412a04c` |
| `src/include/config_0250.h` | verbose define removed | `040dad6d4c10ee9206ac6b696688d965a753ec96d2d041131246ab185281108a` |
| `src/source/hv_defeat_0250.c` | verbose traces removed | `fcf6deda23406225a49efa0f2ab1dd8e7f2dda5978defca78230e643b8955949` |
| `src/source/gpu.c` | verbose lines removed | `445f7703e8da195b331276095e422ca60a6562220af1c67d0efce2153cb2b5be` |
| `src/source/gpu_dma_0250.c` | verbose lines removed | `19c72ed3c1399732f8cea65f29cd2e23572662586d42e5d59c840bf47c17667e` |
| `src/source/loader.c` | verbose lines removed | `42fba4e7febfcc2683f2bbc9879066489fcc0be0d4c6dc21e22c8bd12c4a5d02` |
| `src/source/loader_0250.c` | verbose lines removed | `9b532698dcbdc2891c42161ab4e45af98b388b5700a880e6cdfb3e61c2635f84` |
| `src/source/fw250_early_resume.c` | verbose lines removed | `8e5cca09fbfff7d45964547db083cf1406b109ca254a671821df76846f7db184` |
| `src/source/firmware.c` | verbose line removed | `5d2db0438d01e02fda5e9b3ef3de43635487862f538b44830648e7f1bc4ac9eb` |
| `src/source/prepare_resume.c` | verbose lines removed | `fbb2cb4fc124ee66bc5eb5584a7547c3f2f62a4eea1844b089b15255cfc86c10` |
| `src/source/utils.c` | verbose lines removed | `84c89dfedc2734f1beeedcfafd7cab97a608883b1e1e4e8345368664991da5e2` |
| `src/shellcode_kernel_0250/boot_linux.c` | research UART markers removed; converter bring-up kept | `311e7a849c5eec7fa40a923750f6f60a3cae90da006839953055bbda38bc881f` |

- Cr0wTom original upstream diagnostics kept unchanged: `[K25:04]` in the wake stage,
  `[P25:*]`/`uart_puts_early` in the userland HV path, `[H25:*]` in the HV stage.
- Functional checks kept: E820 reserve (`0x01000000–0x04000000` device reserved), 256 MiB
  per-file initrd limit, 287.93 MiB cave, 120 B kernel-stage ABI, HDMI converter bring-up.
- Boot-test status: the cleaned ELF is built and host-verified; functional behaviour is unchanged from the v2.0.0 lineage, and owner boot runs 24 and 25 showed the single notification box and a Bazzite boot.

## 8. v2.2.0 2 GB VRAM range (2026-12-19)

Graphics-memory ceiling raised from 1 GiB to 2 GiB (`0x80000000`); the 512 MiB default is unchanged.
Changed files and their sha256 after the change:

| File | Change | sha256 |
|---|---|---|
| `src/source/loader_0250.c` | VRAM acceptance upper bound `0x40000000` → `0x80000000` | `cfc67bd85b59cc8a23f5459a8dac82aace2c119a8a77a84d4027810fa8221079` |
| `src/shellcode_hv_0250/boot_linux.c` | HV VRAM guard upper bound `0x40000000` → `0x80000000` | `ab7efb7e6a278715b1b35c823af51b1fec2d46cfa387938e25dab89398de47d2` |

- No other source file changed. The lower bound (`0x04000000`, 16 MiB) and the 16 MiB alignment
  test are unchanged; `src/include/config_0250.h` still defines the 512 MiB default (`VRAM_SIZE`).
- Owner-measured: Run 26 booted Bazzite at 2048 MB VRAM; full 6-test USB battery all pass
  (209 streams, ~679 GB, 0 USB errors); memory layout unchanged from v2.1.
- Wi-Fi did not start on Bazzite in Run 26; known Bazzite issue, not the loader.
