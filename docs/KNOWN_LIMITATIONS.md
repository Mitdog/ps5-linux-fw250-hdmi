# Known Limitations

## Automatic idle/suspend display restoration

After Linux enters automatic idle/suspend, the television responds to keyboard and mouse activity, but the Linux desktop does not become visible again. The underlying cause has not been established.

This is a known limitation of the released result, not a release blocker. Community developers are welcome to investigate and resolve it independently.

**Recommended workaround:**

- Disable automatic suspend.
- Set screen blanking to **Never**.

These settings avoid the known idle/suspend path that leaves the desktop not visible again. They do not fix the underlying issue; they avoid triggering it.

## Upstream / hardware limitations

The upstream `ps5-linux` ecosystem documents several display and platform limitations that remain applicable:

- Some monitors and capture devices show a black screen; monitor compatibility varies.
- HDMI audio may not work on some monitors.
- 1440p and 2160p video output may not work on some monitors.
- The screen saver/screen-blanking behavior has upstream bugs.
- Standby/resume is not supported as a general feature.
- Monitor hot-swapping may not update resolution automatically.
- M.2 SSD support depends on firmware/model and has upstream restrictions.
- Only firmware 2.50 is targeted by this release.

See the upstream README in `docs/UPSTREAM_README.md` for the upstream guidance and workarounds that predate this release.

## Verification scope

The release was verified on **one owner console and one display path**:

- Five consecutive boots produced native HDMI output.
- A fresh USB stick with a brand-new Linux image also produced native HDMI output.

This is not a claim of universal compatibility, nor an independently verified world first. Other consoles, monitors, capture devices, firmware revisions, and Linux images may behave differently.

## Support status

This is a completed personal research project contributed to the community. No ongoing development, maintenance, technical support or future updates are promised.
