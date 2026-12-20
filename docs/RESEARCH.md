# Firmware 2.50 Loader — Public Research Notes

This document describes the **display-initialization** work. The v2.0.0 loader research is in two
companion documents:

- [`USB_LOW_RAM_FIX.md`](USB_LOW_RAM_FIX.md) — the low-RAM window as the USB crash cause, the E820
  reserve as the fix, and before/after evidence.
- [`INITRD_SIZE.md`](INITRD_SIZE.md) — the old 32 MiB initrd limit, the directory-page change, the new
  256 MiB limit, and how to raise it later.

The display notes below remain the HDMI part of the research. They are not a vulnerability disclosure, and intentionally exclude firmware images, BIOS/VBIOS data, encryption keys, console identifiers, and private logs. All technical constants here are also present in the released source.

## Context

The firmware-2.50 `ps5-linux` loader successfully booted Linux, trained the DisplayPort link, and initialized the AMD GPU, but the display bridge/converter remained silent. The Linux desktop could be reached, but the television stayed black.

The upstream firmware-11.xx loader performs an explicit display-converter sequence before the Linux handoff. The firmware-2.50 loader did not. That difference was the working hypothesis and became the implementation target.

## Firmware-11.xx reference sequence

The upstream loader calls, in order:

1. `transmitter_control(0x4C, &params)` — `DIG1TRANSMITTERCONTROL` with 16-byte v1_6 parameters.
2. `mp3_initialize(0)`.
3. `mp3_invoke(21, req, rsp)` — HDCP packet enable, `mode=1`, `be=0`.
4. `mp3_invoke(22, req, rsp)` — output enable, `mode=1`, `be=0`.

The same sequence was transplanted as measured constants into the firmware-2.50 wake kernel stage.

## Firmware-2.50 constants used

These are runtime offsets added to the kernel-text base (`KT`), not standalone physical addresses:

| Purpose | Firmware-2.50 offset |
|---|---|
| `transmitter_control` wrapper | `KT + 0xAD6770` |
| `mp3_initialize` | `KT + 0x90B870` |
| `mp3_invoke` | `KT + 0x90A6F0` |
| Dispatcher state slot | `KT + 0x8264518` |
| Registered 64 KB GPU VBIOS blob | `KT + 0x8264530` |

The transmitter command is `0x4C`, action `1`, with:

```c
struct t1_dig_transmitter_control_params_v1_6 {
  uint8_t phyid;         // 0
  uint8_t action;        // 1
  uint8_t digmode;       // 0
  uint8_t lanenum;       // 4
  uint32_t symclk_10khz; // 81000
  uint8_t hpdsel;        // 0
  uint8_t digfe_sel;     // 0
  uint8_t connobj_id;    // 0
  uint8_t reserved;      // 0
  uint32_t reserved1;    // 0
};
```

The MP3 request is `req[0] = 0` (be), `req[1] = 1` (mode). The request and response buffers use the FW11-style regions inside the linux_info page:

- response: `phys_to_dmap(args.linux_info_pa) + 0x1000`, size `0x1408`
- request: `phys_to_dmap(args.linux_info_pa) + 0x2420`, size `0x1404`

The buffers are cleared before first use, matching the zero-initialized FW11 static arrays.

## Safety gate

Before any transmitter or MP3 call, the wake stage checks that firmware registered the 64 KB VBIOS blob as the dispatcher state:

```c
state = *(u64 *)(KT + 0x8264518);
expect = KT + 0x8264530;
m0 = *(u8 *)(KT + 0x8264530);
m1 = *(u8 *)(KT + 0x8264530 + 1);
if (state != expect || m0 != 0x55 || m1 != 0xAA) {
  /* skip the calls and return */
}
```

This prevents the test path from calling the transmitter machinery on a boot where the firmware registration did not run.

## Source implementation

Only one loader source file was changed relative to the working baseline:

```text
src/shellcode_kernel_0250/boot_linux.c
```

The new `test1_converter_bringup()` is called from `prepare_linux_0250()` after the VBIOS copy and integrity check:

```c
copy_bytes(vbios_dest, vbios, VBIOS_SIZE);
if (!bytes_equal(vbios_dest, vbios, VBIOS_SIZE)) return -0x2521;

test1_converter_bringup();

copy_bytes(&info, (const void *)phys_to_dmap(args.linux_info_pa), sizeof(info));
```

The implementation uses only measured constants and existing firmware-2.50 functions. It does **not** read a display configuration file, apply an override, toggle a display switch, or perform an MMIO sweep.

## Source provenance of the HDMI change and baseline

The pristine upstream baseline is Cr0wTom `ps5-linux-loader` commit `b50bf8b02da9d0a6de1b03fc4de0a623d1d938f4` (GPLv3). The working source tree also contains an earlier firmware-2.50 research layer associated with Timmy + ChatGPT collaborative work (headless Linux boot, rest-mode/manual-wait behavior, and SSH-connected Linux operation); the archived snapshots do not establish per-file authorship for those intermediate changes, and they are not attributed to Cr0wTom. Oracle's final native-HDMI correction is in `src/shellcode_kernel_0250/boot_linux.c`; the v2.1.0 debug-code cleanup described in `docs/SOURCE_PROVENANCE.md` §7 is also attributable to Oracle (AI engineering assistant), at the owner's direction. Diagnostic snapshots from the earlier research are not included in this public repository. SSH connectivity is provided by the separate Linux image/userspace, not by this loader repository. See `docs/SOURCE_PROVENANCE.md` for the file-level audit.

## Verification

The project owner tested an owner-built ELF from this source on firmware-2.50 hardware:

- Five consecutive boots produced native HDMI output.
- A fresh USB stick with a brand-new Linux image also booted with HDMI output.

The exact console-tested ELF and its checksum are retained in a private archive outside this public repository; no prebuilt binary is distributed.

The source-only release is verified on one console and one display path. It is not a universal-compatibility claim, and it is not claimed as an independently verified world first.

## Open assumptions / limits

- The 16-byte v1_6 transmitter parameter layout is the FW11-style candidate used in the successful test.
- The MP3 request/response placement inside the linux_info page is an FW11-derived layout; it worked in the verified test.
- Monitor compatibility, HDMI audio, and higher-resolution behavior retain upstream limitations.
- Automatic idle/suspend can leave the desktop not visible again; see `KNOWN_LIMITATIONS.md`.

Nothing in this document requires or includes proprietary firmware, BIOS/VBIOS data, encryption keys, or private console data.
