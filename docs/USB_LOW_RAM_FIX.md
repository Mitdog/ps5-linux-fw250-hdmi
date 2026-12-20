# USB Stability Fix — the Low-RAM Window and the E820 Reserve

This document explains the change that stopped the firmware-2.50 USB host-controller
failures under sustained heavy reads and writes, the evidence behind it, and how to apply
the same idea to other firmware.

## Summary

On firmware 2.50 the loader's boot memory map (E820) handed Linux a 1–1008 MiB System-RAM
window that the retail firmware layout keeps reserved. Sustained USB storage load exposed
that window and the AMD USB host controller died. The fix reserves `0x01000000–0x03fffffff`
(16 MB–1 GB) in the loader's E820 and keeps `0x00100000–0x00ffffff` (1–16 MB) as System RAM.
The boot line no longer needs a `memmap=` workaround.

## Symptom before the fix

Sustained heavy reads or writes on USB storage made **both** AMD USB controllers stop
responding on firmware 2.50:

- the rear USB-A controller (PCI `20:00.4`, the `20:00.5` sibling covers front USB-A and USB-C);
- the kernel log shows UAS command timeouts of about 30 seconds, then
  `xHCI host not responding to stop endpoint command … assume dead … HC died`;
- reads and writes both trigger it;
- the console freezes at failure and needs a power-cycle;
- firmware 11.00 with the same drive and install does not crash under the same load.

The old crash pattern was reproduced repeatedly: Runs 13, 15, 17 and 18 faulted 233.563,
235.564, 235.045 and 232.668 seconds after load start. The same load shape on the 11.00
reference console (Run 16) stayed clean for 287 seconds (identical kernel, drive, controller
and queue depth).

## The window (the loader-side difference)

The 2.50 loader's wake-stage E820 emitted:

| Range | Old type | Old size |
|---|---|---|
| `0x00100000–0x03fffbfff` | System RAM | 1007.98 MiB |

Retail 11.00 firmware layout on the identical Salina southbridge emits:

| Range | Type |
|---|---|
| `0x00100000–0x00ffffff` | System RAM (1–16 MB) |
| `0x01000000–0x03fffffff` | reserved (16 MB–1 GB) |

The boot logs line up exactly: the 11.00 reference reports `Memory: …15155288K`, the 2.50 boot
with the old loader reports `Memory: …16187464K`; the difference is `0x3effc000` bytes
(1,032,176 KiB) — the window.

The platform expects 16 MB–1 GB to stay reserved. The old loader handed it to Linux as usable
RAM, and the fault was specific to the 2.50 loader's map.

**Mechanism (open):** the internal host-controller failure is not fully explained. Run 18's
transfer-ring DMA sampling found UAS data buffers at ≥4 GiB on both consoles, never in the
low window, so this is *not* a UAS data-buffer placement problem. What is established by test
is that reserving the window removes the fault. Treat the internal HSE origin as open research
for anyone who wants to go deeper.

## The fix

In `src/shellcode_hv_0250/boot_linux.c`, `setup_e820()`:

```c
append_e820(bp, 0x000000000, 0x000001000, E820_TYPE_RESERVED);
append_e820(bp, 0x000001000, 0x000070000, E820_TYPE_RAM);
append_e820(bp, 0x000070000, 0x000100000, E820_TYPE_RESERVED);
append_e820(bp, 0x000100000, 0x01000000, E820_TYPE_RAM);
append_e820(bp, 0x01000000, 0x040000000, E820_TYPE_RESERVED);
```

- The 1–16 MB range stays System RAM. The running Linux kernel reserves part of it itself; that
  kernel-side behavior is fixed upstream and is not the loader's job.
- The 16 MB–1 GB range is reserved, matching the retail firmware layout.
- The boot line no longer needs `memmap=`. Remove any `memmap=` workaround you added; with the
  E820 fixed it is unnecessary and can change the kernel's map again.

## Before / after evidence

| Evidence | Result |
|---|---|
| Runs 13, 15, 17, 18 (old loader, crash shape) | fault 233.563 / 235.564 / 235.045 / 232.668 s after load start; console freeze |
| Run 16 (11.00 reference, identical shape) | clean for 287 s; 0 host-controller errors |
| Run 23 (2026-12-17, fixed loader) | 6-test USB battery including a cold boot and the old crash pattern: **all pass**; **82,631 probe samples; 0 host-controller errors**; no `memmap=` on the boot line |
| Boot map after the fix | RAM `0x00100000–0x00ffffff`, reserved `0x01000000–0x03fffffff` |

## Applying this to other firmware

1. Read the retail boot map for the firmware you are targeting (the reference console's boot log
   or `/proc/iomem`). Note which ranges the platform reserves above the first megabyte.
2. In your loader's wake-stage E820, keep the kernel's low-RAM needs as System RAM and mark the
   platform-reserved window reserved. Do not hand platform-reserved memory to Linux.
3. Do not use `memmap=` as a permanent workaround when the loader's own E820 can be corrected.
4. Verify with the boot map, `/proc/zoneinfo` and a USB battery that includes a cold boot and
   the old crash shape; count host-controller errors.

## What is untested

- USB battery on the release loader: **tested in Run 26** (Bazzite at 2 GB) — all pass;
  **209 streams, ~679 GB, 0 USB errors**.
- Universal behavior across console models, USB enclosures and firmware revisions: not tested.
- The internal host-controller HSE mechanism: not proven; see above.
