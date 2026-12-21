<div align="center">

# 📱 OPPO Find X3 Neo · `CPH2207`

![Model](https://img.shields.io/badge/model-CPH2207EEA%20(OP4F0BL1)-0B8457)
![SoC](https://img.shields.io/badge/SoC-Snapdragon%20865%20(SM8250)-325EA8)
![State](https://img.shields.io/badge/state-bringup%20active-yellow)
![Units](https://img.shields.io/badge/measured%20on-1%20unit-lightgrey)

[⬅ Back to overview](../../README.md) · [🔬 Full measurements](status-details.md)

</div>

✅ works · 🟡 partial · ⚪ not measured · 🔴 blocked

Measured on one `CPH2207EEA` (unit `mb014`), kernel `7.3.9-g626df16b475b` (branch `mb014-bringup`, `2026-12-20`), Debian 13 (`trixie`) rootfs on `userdata`, booted via `fastboot boot` from the unlocked ABL. Results do not transfer to other units or models.

## 🧱 Core

| | Area | State | Open |
|---|---|---|---|
| ✅ | Boot, storage | Linux `7.3.9` boots via `fastboot boot`; Debian 13 ext4 rootfs on `/dev/sda11` (`221G`), PID 1 systemd, verified across reboots (`2026-12-20`) | Long soak |
| ✅ | USB | NCM gadget `18d1:d001`, SSH key-only on `172.16.42.1`, rescue-only `metric 1000` route (`172.16.42.2`); `soft_connect` disconnect/reconnect & DHCP renewal passed (`2026-12-20`) | Physical cable replug |
| ✅ | Fastboot return | 600 s watchdog returns a dead-link boot to fastboot (`#18`); 26 min idle without false trigger (`2026-12-20`) | |
| ✅ | Wi-Fi | QCA6390 `ath11k`; scan `66–71` BSS; WPA2 profile connected, reboot-persistent, `metric 400` default route (`2026-12-20`) | Roaming/soak |
| ⚪ | Bluetooth | `uart6` (`serial@998000`) + `qcom,qca6390-bt` serdev DTS landed (`#26`, build-only; device bring-up pending host step); bindings validated (dtschema) | Firmware staging, `bluez`, `fastboot boot`, `hci0`/rfkill verification (pending external host) |
| ✅ | GPU | Adreno 650 GLES2 + dmabuf rendering in `keel`; post-root `a650_sqe.fw`/`a650_gmu.bin` loaded, zero faults/hangchecks (`2026-12-20`) | Vulkan |

## 🖥️ Display and input

| | Area | State | Open |
|---|---|---|---|
| ✅ | Display | Native panel `panel-amb655x` on `msm_dpu`, `DSI-1` `1080x2400`, backlight (`#20`) | |
| ✅ | 90 Hz | `keel.ini` `1080x2400@90Hz`; two 10-min DSI stability runs passed with `0` new errors (`2026-12-20`) | |
| ✅ | Touch | `s6sy792` works; event-stack clear fix `197c19905`, owner-confirmed (`#24`) | |

## 🧩 UI (deck / keel / rudder)

| | Area | State | Open |
|---|---|---|---|
| ✅ | UI stack | `deck`, `keel` (wlroots `0.20.2`), `rudder` built natively on device; shell renders on the AMOLED via native DRM (`#24`) | |
| ✅ | Lockscreen | Removed persistently (`deck --unlocked` + compiled gschema override); reboot + 10-min idle verified unlocked (`2026-12-20`) | |

## 🔋 Power

| | Area | State | Open |
|---|---|---|---|
| 🟡 | Battery, charging | `bq28z610-0` (`i2c16@0x55`), full `mp2650` driver (`mp2650-charger`, `i2c5@0x5c`, read-only probe; device verification pending), `mps,mp2650.yaml` binding landed, `battery` 2S design node & one-way `power-supplies` pairing done (device verification pending), read-only `pm8150b-charger` (`qcom,monitor-only`); `da9313@0x68` audited; `upower` + `deck` icon & `%` label live (`#25`); HEAD battery stack built (device verification pending); bindings validated (dtschema) | Wall-charger swap, `deck` `PENDING_CHARGE`, `mp2650`/DT device verification |

## ⚪ Not measured

Modem, GNSS, NFC, sensors, audio, cameras.
