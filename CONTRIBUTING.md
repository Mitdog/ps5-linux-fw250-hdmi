# Contributing

This is a **completed personal research project** contributed to the community. Community members are welcome to fork, modify and independently maintain it under the included GPLv3 license. There is no ongoing development, maintenance, technical support or future update schedule.

## Scope of contributions

Useful contributions include:

- Independent fixes for the known idle/suspend display-restoration limitation.
- Additional monitor/HDMI compatibility testing and documentation.
- Build reproducibility, portability, and packaging improvements.
- Upstream-compatible bug fixes and documentation corrections.
- Source-level investigations that preserve the released safety gates and working test path.

Please do not submit:

- Proprietary firmware, BIOS/VBIOS images, kernel text dumps, encryption keys/keyseeds, or restricted third-party material.
- Credentials, SSH keys, tokens, console serial numbers, IP addresses, or private logs.
- Compiled binaries or release archives presented as tested releases.
- Security findings without coordinated disclosure; report sensitive issues privately to the maintainers first.

## License of contributions

By contributing code or documentation, you agree that your contribution is provided under **GNU GPL v3**, matching this repository, and that you have the right to license it that way. Preserve upstream copyright notices, licenses and attribution.

## Build and test expectations

- Build with the upstream `ps5-payload-sdk`; do not add SDK binaries to the repository.
- Test on hardware you own.
- Keep the source tree free of build artifacts; no prebuilt binaries or release archives are tracked or distributed.
- Document the hardware/firmware/monitor used and whether the test is reproducible.
- Do not weaken the state/blob safety gate or remove the known-limitations documentation.

## Reporting issues

When reporting a problem, include:

- Firmware version (2.50 only for this release).
- Console model and display/monitor model.
- Git commit and local build details (SDK/toolchain versions).
- Steps attempted and observed LED/TV behavior.
- Relevant logs only; strip credentials, addresses, serial numbers, and private data.

Do not include private console identifiers or proprietary firmware contents in public issues.

## No support guarantee

This project is provided as-is under GPLv3, without warranty. The release team does not promise support, maintenance, updates, or compatibility with additional hardware.
