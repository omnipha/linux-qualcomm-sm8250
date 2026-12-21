# Linux on Qualcomm SM8250

Mainline-based Linux kernel tree for devices using the Qualcomm Snapdragon 865 platform (`SM8250`, including 865+ and 870). The measured targets are the OnePlus 8 Pro (`instantnoodlep`) and the OPPO Find X3 Neo (`CPH2207`).

This is a kernel source tree, not a bootable image and not an installer.

## Source

- Upstream: [postmarketOS SM8250 kernel](https://gitlab.postmarketos.org/soc/qualcomm-sm8250/linux)
- Historical base tag: `sm8250-7.2.0_git20261010`
- Current `main`: Linux 7.3.9 (`95e147218ca1` plus the staged-image record). The 67 commits from `linux-7.2` are ported ([#16](https://github.com/omnipha/linux-qualcomm-sm8250/issues/16), closed).
- A boot image for that tree is staged and has not been flashed or booted ([#17](https://github.com/omnipha/linux-qualcomm-sm8250/issues/17)). The measured phone still runs `7.2.0-ga01a3d67b46e`.

The GitLab URL currently redirects to `gitlab.nura.eco`.

## Devices

The table lists every device tree in this tree, using the real `model` property of each source file. A device tree does not by itself prove working hardware support. "Device tree present" means Omnipha has not tested that device; two devices have measured status pages: the OnePlus 8 Pro ([status](Documentation/instantnoodlep/STATUS.md)) and the OPPO Find X3 Neo ([status](Documentation/cph2207/STATUS.md)).

| Device | Codename | Status |
|---|---|---|
| OnePlus 8 Pro (`instantnoodlep`) | `instantnoodlep` | Measured on Linux 7.2.0; [status](Documentation/instantnoodlep/STATUS.md), [open work](https://github.com/omnipha/linux-qualcomm-sm8250/issues?q=is%3Aissue+is%3Aopen) |
| OPPO Find X3 Neo (`CPH2207`) | `OP4F0BL1` (`hima`) | Measured on Linux 7.3.9: boot, Debian rootfs, display, touch, Wi-Fi, UI; [status](Documentation/cph2207/STATUS.md). [#7](https://github.com/omnipha/linux-qualcomm-sm8250/issues/7) to [#10](https://github.com/omnipha/linux-qualcomm-sm8250/issues/10), [#18](https://github.com/omnipha/linux-qualcomm-sm8250/issues/18) to [#20](https://github.com/omnipha/linux-qualcomm-sm8250/issues/20), [#25](https://github.com/omnipha/linux-qualcomm-sm8250/issues/25) |
| OnePlus 8T (`kebab`) | `kebab` | Device tree present; not tested by Omnipha |
| Lenovo Xiaoxin Pad Pro 12.6 (`q706f`) | `q706f` | Device tree present; not tested by Omnipha |
| Samsung Galaxy S20 (`x1q`) | `x1q` | Device tree present; not tested by Omnipha |
| Samsung Galaxy S20 FE (`r8q`) | `r8q` | Device tree present; not tested by Omnipha |
| Sony Xperia 1 II (`pdx203`) | `pdx203` | Device tree present; not tested by Omnipha |
| Sony Xperia 5 II (`pdx206`) | `pdx206` | Device tree present; not tested by Omnipha |
| Xiaomi Mi Pad 5 Pro, BOE and CSOT panels (`elish`) | `elish` | Device tree present; not tested by Omnipha |
| Xiaomi Mi Pad 5 Pro 5G (`enuma`) | `enuma` | Device tree present; not tested by Omnipha |
| Xiaomi Pad 6, CSOT and Tianma panels (`pipa`) | `pipa` | Device tree present; not tested by Omnipha |
| Qualcomm SM8250 HDK (`sm8250-hdk`) | `sm8250-hdk` | Device tree present; not tested by Omnipha |
| Qualcomm SM8250 MTP (`sm8250-mtp`) | `sm8250-mtp` | Device tree present; not tested by Omnipha |

Measurements apply only to the single device they were recorded on. See the measured device statuses ([OnePlus 8 Pro](Documentation/instantnoodlep/STATUS.md), [OPPO Find X3 Neo](Documentation/cph2207/STATUS.md)) and the repository rules in [AGENTS.md](AGENTS.md).

## Current work

Checked against GitHub on 2026-12-17. Closed means the source work is done, not that every later kernel was booted.

| Issue | State | What remains |
|---|---|---|
| [#6](https://github.com/omnipha/linux-qualcomm-sm8250/issues/6) SSC sensors | Delivered, still open | All five sensors measured live on `7.2.0-ga9a912406fd2`. Close after review. |
| [#11](https://github.com/omnipha/linux-qualcomm-sm8250/issues/11) GNSS | Open | Indoor NMEA works. Outdoor fix and suspend/resume do not. |
| [#12](https://github.com/omnipha/linux-qualcomm-sm8250/issues/12) mobile data across suspend | Blocked | Userspace delivered. The `s2idle` test needs owner authorization. |
| [#13](https://github.com/omnipha/linux-qualcomm-sm8250/issues/13) Wake-on-WLAN | Blocked | Image staged. Flash, reboot and wake test need owner authorization. |
| [#14](https://github.com/omnipha/linux-qualcomm-sm8250/issues/14) PM8150B charging | Delivered on 7.2, still open | Safety code is in `main` and was flashed on 2026-11-30. Close after review. |
| [#15](https://github.com/omnipha/linux-qualcomm-sm8250/issues/15) modem death | Running, still open | Diagnostic kernel `7.2.0-ga01a3d67b46e` is running. The soak and recovery tests have not run. |
| [#17](https://github.com/omnipha/linux-qualcomm-sm8250/issues/17) 7.3.9 boot image | Staged, still open | Image and hashes are ready. It is not flashed and not booted. |

## Measured on one OnePlus 8 Pro

The changes on `omnipha` come from the recorded source patches in [omnipha/linux-sm8250](https://github.com/omnipha/linux-sm8250):

| Area | In this tree | Verification |
|---|---|---|
| Display panel | Samsung AMS678UW01 bindings, driver and device tree | Source integrated; combined boot from this tree not yet tested |
| Audio | WCD9385 and MI2S device-tree wiring | Source integrated; boot from this tree not yet tested |
| Cameras | IMX689, IMX586, IMX471, S5K3M5, GC5035, focus actuators and CAMSS changes | Source integrated; boot from this tree not yet tested |
| GPU and fastboot | GPU enabled with measured firmware name and power-on modes | Device tree compiled; boot from this tree not yet tested |

The device tree `sm8250-oneplus-instantnoodlep.dtb` was compiled from this branch with `ARCH=arm64 LLVM=1` on 2026-11-14. The full kernel image and modules have not yet been built or booted from this repository.

Firmware blobs are not included. The GPU entry only names `qcom/sm8250/OnePlus/instantnoodlep/a650_zap.mbn`.

## Build the device tree

```sh
git clone --branch omnipha https://github.com/omnipha/linux-qualcomm-sm8250.git
cd linux-qualcomm-sm8250
make O=out ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig
make O=out ARCH=arm64 LLVM=1 dtbs
```

Output: `out/arch/arm64/boot/dts/qcom/sm8250-oneplus-instantnoodlep.dtb`.

The configuration starts from the pinned postmarketOS SM8250 configuration. It builds the OnePlus panel driver into the kernel and enables the camera sensor and focus drivers as modules. A complete kernel build is:

```sh
make -j"$(nproc)" O=out ARCH=arm64 LLVM=1 Image modules dtbs
```

That full build has not yet been run from this repository. Clang, LLD, LLVM, flex, bison, bc, OpenSSL, pahole and Python are required.

Do not flash the result without a verified backup and recovery path. This repository does not provide an installer.
