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
- Final native-HDMI correction: **Oracle (Maya XS)**, at Timmy's direction. This produced the owner-verified HDMI output.
- The exact console-tested ELF and its checksum are retained in a private local archive outside this public repository. No compiled binary or source archive is distributed here.
- The private archive also contains the preserved source archive and the original release checksum file. The public repository retains only source, build instructions, documentation, attribution, licensing, verified test results, and known limitations.

## Attribution conclusion

- Foundational loader code and documentation: Cr0wTom upstream and the wider PlayStation homebrew community.
- Firmware-2.50 boot/headless/SSH-era modifications: associated with Timmy + ChatGPT collaborative research; individual file-level authorship is not conclusively established from archived snapshots.
- Final native-HDMI correction: Oracle (Maya XS).
- Repository documentation/distribution: Oracle for Timmy's project.
- No ownership of foundational community work is claimed.

The working source code remains unchanged. The verified console-tested ELF and source archive are retained privately; this repository now contains no compiled artifacts or release packaging.
