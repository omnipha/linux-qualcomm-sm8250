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
| OPPO Find X3 Neo (`CPH2207`) | `OP4F0BL1` (`hima`) | Measured on Linux 7.3.9: boot, Debian rootfs, display, touch, Wi-Fi, UI; see [Documentation/cph2207/STATUS.md](Documentation/cph2207/STATUS.md) for the #28 blanked-panel state (`card1-DSI-1` `disabled`/`dpms=Off`, `bl_power=4`, `fb0/blank=4`) and root-gated unblank. [#7](https://github.com/omnipha/linux-qualcomm-sm8250/issues/7), [#18](https://github.com/omnipha/linux-qualcomm-sm8250/issues/18), [#19](https://github.com/omnipha/linux-qualcomm-sm8250/issues/19), [#20](https://github.com/omnipha/linux-qualcomm-sm8250/issues/20), [#23](https://github.com/omnipha/linux-qualcomm-sm8250/issues/23), [#24](https://github.com/omnipha/linux-qualcomm-sm8250/issues/24), [#25](https://github.com/omnipha/linux-qualcomm-sm8250/issues/25), [#26](https://github.com/omnipha/linux-qualcomm-sm8250/issues/26), [#28](https://github.com/omnipha/linux-qualcomm-sm8250/issues/28), [#29](https://github.com/omnipha/linux-qualcomm-sm8250/issues/29) |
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

Checked against GitHub on 2026-12-28.
Closed means the source work is done, not that every later kernel was booted. Non-CPH2207 rows below (`#6`, `#11`, `#12`, `#13`, `#14`, `#15`, `#17`) were carried forward verbatim with only their open state re-checked on GitHub, not re-measured.

| Issue | State | What remains |
|---|---|---|
| [#6](https://github.com/omnipha/linux-qualcomm-sm8250/issues/6) SSC sensors | Delivered, still open | All five sensors measured live on `7.2.0-ga9a912406fd2`. Close after review. |
| [#11](https://github.com/omnipha/linux-qualcomm-sm8250/issues/11) GNSS | Open | Indoor NMEA works. Outdoor fix and suspend/resume do not. |
| [#12](https://github.com/omnipha/linux-qualcomm-sm8250/issues/12) mobile data across suspend | Blocked | Userspace delivered. The `s2idle` test needs owner authorization. |
| [#13](https://github.com/omnipha/linux-qualcomm-sm8250/issues/13) Wake-on-WLAN | Blocked | Image staged. Flash, reboot and wake test need owner authorization. |
| [#14](https://github.com/omnipha/linux-qualcomm-sm8250/issues/14) PM8150B charging | Delivered on 7.2, still open | Safety code is in `main` and was flashed on 2026-11-30. Close after review. |
| [#15](https://github.com/omnipha/linux-qualcomm-sm8250/issues/15) modem death | Running, still open | Diagnostic kernel `7.2.0-ga01a3d67b46e` is running. The soak and recovery tests have not run. |
| [#17](https://github.com/omnipha/linux-qualcomm-sm8250/issues/17) 7.3.9 boot image | Staged, still open | Image and hashes are ready. It is not flashed and not booted. |
| [#7](https://github.com/omnipha/linux-qualcomm-sm8250/issues/7) CPH2207 DTS and USB boot image | Tracking, still open | Child tasks `#8`, `#9`, `#10` closed `2026-12-20`. `7.3.9-g626df16b475b` boots with NCM `18d1:d001` and key-only SSH on `172.16.42.1` (`2026-12-20`); at `2026-12-23T01:39Z` `usb0` is `NO-CARRIER` (live SSH probe needs physical cable replug / host carrier). Close after review. |
| [#18](https://github.com/omnipha/linux-qualcomm-sm8250/issues/18) CPH2207 Fastboot return | Measured on `fastboot boot`, still open | 600 s boot-time watchdog verified (`2026-12-20`); at `2026-12-23T01:39Z` `mb014-net-watchdog.service` exited `0/SUCCESS` (`inactive (dead)` since `1970-01-01`). Post-boot watchdog is disarmed once healthy; flashed-`boot` path not measured. |
| [#19](https://github.com/omnipha/linux-qualcomm-sm8250/issues/19) CPH2207 text console and pstore | Partial, still open | `console=tty0 fbcon=nodefer`, `tty0`/`ramoops-1`, `fb0`/`fbcon`, and `pstore` mount confirmed read-only (`2026-12-28`; `/sys/module/fbcon` built into `/sys/module/fb`, `pstore` contents `Permission denied` unprivileged). Warm-panic persistence passed on `7.3.9-g03e7c126e8fe` (`2026-12-20`), not re-measured on `7.3.9-g626df16b475b` (reboot-gated; `CONFIG_PSTORE_FTRACE` unset). Panel blanked (`fb0/blank=4`, `#28` root-gated unblank); initramfs status screen not measured (reboot/NCM path needs a host carrier; `usb0` `NO-CARRIER`); owner visual check pending. |
| [#20](https://github.com/omnipha/linux-qualcomm-sm8250/issues/20) CPH2207 AMOLED display | Partial, still open | `panel-amb655x` (`AMB655XL08`, `oppo,amb655xl08`) on `msm_dpu` (`card1-DSI-1` `1080x2400`, `2026-12-23T01:39Z`); acceptance names `/dev/dri/card0`, absent on this unit (measured node `/dev/dri/card1` / `by-path/platform-ae01000.display-controller-card`). Panel blanked (`2026-12-28 #28`); root-gated unblank & durable fix, visual/camera confirmation, and `gpio61`/`gpio8` check pending. |
| [#23](https://github.com/omnipha/linux-qualcomm-sm8250/issues/23) CPH2207 (`mb014`) Debian trixie PID 1 | Partial, still open | Debian 13 (`trixie`) ext4 on `/dev/sda11`, PID 1 `systemd`, `7.3.9-g626df16b475b`. Soak recorded in [status-details.md](Documentation/cph2207/status-details.md) (`2026-12-28 #23`, as of `2026-12-28T05:42:55Z`: `7d10h00m17s`, `640817.40` s, `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`; unprivileged read-only scope, system/kernel journal root-gated). `apt` over the NCM route NOT met (`usb0` `172.16.42.1/24`, `NO-CARRIER`, `state DOWN`; needs a host carrier); physical cable replug pending; real upgrade root-gated. |
| [#24](https://github.com/omnipha/linux-qualcomm-sm8250/issues/24) CPH2207 (`mb014`) UI stack | Partial, still open | `deck`, `keel` (`wlroots 0.20.2`), `rudder` built natively on device and rendered on AMOLED via native DRM (`2026-12-20`); lockscreen removed persistently. `2026-12-28` read-only check shows `omnipha-ui.service`/`seatd.service` active; no new visual observation on this boot because panel is blanked per `#28` (root-gated unblank pending). Owner visual check pending; touch stays closed. |
| [#25](https://github.com/omnipha/linux-qualcomm-sm8250/issues/25) CPH2207 battery and charging | Partial, still open | `bq28z610-0`, `mp2650-charger` (read-only probe), `mps,mp2650.yaml`, `battery` 2S node & `power-supplies` pairing, read-only `pm8150b-charger`, `upower` + `deck` icon & `%` live (`HEAD` battery stack built, device verification pending). Owner wall-charger measurement, `deck` `PENDING_CHARGE` (audited binary staged, root install pending), and `mp2650`/DT device verification remain; acceptance names `/sys/class/power_supply/battery` and `usb` (absent; real nodes `bq28z610-0`, `mp2650-charger`, `pm8150b-charger`, see [battery-acceptance-paths.md](Documentation/cph2207/battery-acceptance-paths.md)). |
| [#26](https://github.com/omnipha/linux-qualcomm-sm8250/issues/26) CPH2207 (`mb014`) QCA6390 Bluetooth | Staged / blocked, still open | `uart6` + `qcom,qca6390-bt` serdev DTS landed (build-only, dtschema validated); firmware & `bluez` staged unprivileged ([bluetooth-firmware-staging.md](Documentation/cph2207/bluetooth-firmware-staging.md), `e73e0e87a334`). Root install of firmware into `/lib/firmware/qca` + `bluez`, `fastboot boot`, and `hci0`/rfkill verification pending (root / external host). |
| [#28](https://github.com/omnipha/linux-qualcomm-sm8250/issues/28) CPH2207 (`mb014`) blanked panel | Blocked (root-gated), still open | Panel blanked (`card1-DSI-1` `connected`/`disabled`/`dpms=Off`, `bl_power=4`, `brightness=400`, `actual_brightness` `EINVAL`, `fb0/blank=4`, mtime `2026-12-21 18:20:49.93 +0000`) by `mb014-screen-blank.service` (`AddIdleWatch(300000)` -> `SetActive(true)`, resume only via `AddUserActiveWatch` `WatchFired` on root-only `deck` session bus). Root-gated unblank recovery & durable fix (recommend masking `mb014-screen-blank.service`, not applied); owner visual/camera confirmation pending afterward. |
| [#29](https://github.com/omnipha/linux-qualcomm-sm8250/issues/29) CPH2207 (`mb014`) audio path | DTS-present / device-unverified, still open | Host-only DTS (`&adsp`, `&i2c15`, `&wsamacro`/`&rxmacro`/`&txmacro`, `&swr0`-`&swr2`, `&sound` `mm1`-`mm3` frontend links) + `CONFIG_SND_SOC_AK4375=m` (`CONFIG_QCOM_Q6V5_PAS=m` sufficient); `CHECK_DTBS=y` / `dt-validate` `0` findings. `adsp.mbn` firmware-gated (absent from `/lib/firmware/qcom/sm8250/oppo/cph2207/`); `#28` blanked-panel gate active (root-gated unblank pending); codec/amp children and backend `*-dai-link` nodes stay `disabled` pending stock `dtb12`/`dtbo26` details and `ak4376` driver support. |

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
