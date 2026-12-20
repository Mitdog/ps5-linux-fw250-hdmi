# Initrd Size Limit — from 32 MiB to 256 MiB per file

This document explains the old firmware-2.50 initrd limit, why it existed, what this release
changed, the new limit, how to raise it again later, and what it means for large distribution
images. The same structure applies to other firmware loaders.

## Summary

The loader mapped each Linux image file (`bzImage` and `initrd.img`) through a page list:
a 16 KiB staging page holding 2048 8-byte physical-page pointers. One list page per file
capped each file at **32 MiB**. This release chains up to 8 list pages through a directory page,
raising the per-file limit to **256 MiB**, and raises the combined cave capacity to
**287.93 MiB**. A 110 MB initrd now boots.

## The old limit and why it existed

- Page size `PAGE_SIZE = 0x4000` (16 KiB). Each list page holds
  `PAGE_SIZE / sizeof(uint64_t)` = **2048** physical-page pointers.
- The old loader stored one list page per file and rejected anything larger than
  `2048 × 16 KiB = 33,554,432 B = 32 MiB` (`FW250_TABLE_CAPACITY`).
- The kernel stage enforced the same cap: `bz_page_count > 2048 || initrd_page_count > 2048`,
  and the copy path rejected `page_count > 2048`.
- A second, independent cap bounded the **combined** bzImage + initrd: the loader reserved a
  fixed cave ending at `hv_stack_floor − cave_bzImage = 268,365,824 B = 255.93 MiB`, with the
  hv stack placed at `cave + 0x10000000`.
- Matching measured behavior: 26.5 MB and 27.2 MB booted (below 32 MiB); 50.7 MB and 110 MB
  stopped immediately after `[FW250-FETCH] mapping target=0xffff800000d08000 size=…`. Both
  images are subject to the same per-file cap.

## What changed

- **Directory page + list pages.** Each image's page table now starts with a directory page
  holding up to 8 list-page physical addresses; each list page still holds 2048 page pointers.
  This gives `2048 × 8 × 16 KiB = 16384 × 16 KiB = 268,435,456 B = 256.0 MiB` per file.
- `src/include/config_0250.h`: `FW250_LIST_ENTRIES` (2048), `FW250_MAX_LIST_PAGES` (8),
  `FW250_MAX_FILE_PAGES` (16384).
- `src/source/fw250_early_resume.c`: stores the directory page and up to 8 list pages.
- `src/shellcode_kernel_0250/main.c`: `hash_page_starts` walks directory → list pages and uses
  the new file-page cap.
- `src/shellcode_kernel_0250/boot_linux.c`: `copy_pages_dmap` walks directory → list pages.
- `src/shellcode_hv_0250/main.c` and `src/include/config_0250.h`: hv stack base moved to
  `cave + 0x12000000` (stack literal `0x112000000`), raising the combined cave capacity to
  `301,920,256 B = 287.93 MiB`.
- `src/source/loader_0250.c`: clean-exit guard for files above 256 MiB (a clear message instead
  of a partly mapped boot).
- `shellcode_kernel_args` ABI is unchanged at 120 B.

**Important:** the on-media format changed from one list page to a directory page. The loader
and the kernel stage must ship together from this release; do not mix old and new stages. The
loader is not backward compatible with the previous page-list format.

## New limit

- **Per file:** 16,384 pages × 16 KiB = **256.0 MiB** (bzImage and initrd each).
- **Combined bzImage + initrd:** **287.93 MiB** (301,920,256 B).

## How to raise it later

1. Raise `FW250_MAX_LIST_PAGES` (currently 8). The directory page has
   `PAGE_SIZE / sizeof(uint64_t)` = 2048 slots, so up to 2048 list pages are structurally
   possible; update `FW250_MAX_FILE_PAGES` to match.
2. Raise `hv_base_rsp` in `src/include/config_0250.h` and the matching hv stack literal in
   `src/shellcode_hv_0250/main.c` so the combined cave stays above the largest bzImage +
   initrd pair. Cave capacity is `hv_stack_floor − cave_bzImage`.
3. Rebuild **both** stages (and then the loader ELF) — the format change means loader and kernel
   stage must ship together.
4. Re-verify the cave address lies inside System RAM and that a large initrd boots on hardware.

## What it means for large distributions

Distribution initrds are growing: modules, firmware blobs and microcode are packed into the
initrd, and images such as Bazzite Deck now exceed the old 32 MiB cap (it stopped at 50.7 MB
and 110 MB on the old loader). The new 256 MiB per-file limit covers current large images; the
combined 287.93 MiB cave remains the practical ceiling for bzImage + initrd together. If a
distribution grows past it, raise the cave as described above rather than trimming the initrd.

## Verified

- Old loader: **26.5 MB** and **27.2 MB** initrd booted; **50.7 MB** and **110 MB** stopped at
  `[FW250-FETCH] mapping target=…`.
- New loader: **110 MB initrd boots** (Bazzite Deck v3.5.10, kernel 7.3.9) with **0 USB errors**.
- Ubuntu image on the release loader: **untested since the initrd change**.

## Applying this to other firmware

The structure generalizes: a page-list based loader has a per-file cap of
`entries × page_size`; chaining list pages through a directory page multiplies it without
changing the 120 B kernel-stage ABI. Combined cave capacity must be raised separately by
moving the hv stack base. Verify with a real large-image boot and the same boot map checks.
