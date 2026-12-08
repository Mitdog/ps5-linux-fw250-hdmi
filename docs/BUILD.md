# Building the Loader

This repository ships the loader source tree in `src/` only. No prebuilt ELF binary or release archive is distributed; build the loader locally.

## Prerequisites

On a Linux x86-64 build host:

- `gcc`, `ld`, `objcopy`, `xxd`, `python3`
- GNU make
- The upstream PS5 payload SDK (`ps5-payload-sdk`) installed outside this repository
- On ARM64 hosts, install the x86-64 cross-compilation tools if needed:
  ```bash
  sudo apt install gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu
  ```

The SDK is **not redistributed** here. Install it from the upstream `ps5-payload-dev/sdk` project and consult its license.

## Build

```bash
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
cd src
make
```

The top-level `src/Makefile` builds the shellcode stages first, then compiles the loader source and links:

```text
src/bin/ps5-linux-loader.elf
```

The stage outputs and generated headers are build artifacts. They are ignored by `.gitignore` and are not part of the source release.

To rebuild from scratch:

```bash
cd src
make clean
make
```

## Build output and verification

A successful build produces:

```text
src/bin/ps5-linux-loader.elf
```

This repository does not distribute a prebuilt ELF or a published SHA-256 checksum. The exact console-tested ELF and its checksum are retained in a private archive outside the public repository.

The console-tested ELF was produced from this working firmware-2.50 source and was run by the project owner. A clean build may still differ byte-for-byte if toolchain versions differ; build from the same source and test on hardware you own.

## Build notes

- The build is for the PS5 payload SDK, not a normal host application. It is a freestanding kernel-stage loader.
- The source includes relocation checks (`tools/check_shellcode_relocations.py`) that run during stage builds.
- Do not add firmware images, BIOS/VBIOS blobs, encryption keys, or proprietary files to the source tree.
- The generated `shellcode_*.h` headers are derived from the generated `.bin` files; they are not source files.
- Do not add prebuilt binaries, release archives, or checksum files to the repository.
