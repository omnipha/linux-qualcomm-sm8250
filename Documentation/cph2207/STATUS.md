<div align="center">

# 📱 OPPO Find X3 Neo · `CPH2207`

![Model](https://img.shields.io/badge/model-CPH2207EEA%20(OP4F0BL1)-0B8457)
![SoC](https://img.shields.io/badge/SoC-Snapdragon%20865%20(SM8250)-325EA8)
![State](https://img.shields.io/badge/state-bringup%20active-yellow)
![Units](https://img.shields.io/badge/measured%20on-1%20unit-lightgrey)

[⬅ Back to overview](../../README.md) · [🔬 Full measurements](status-details.md)

</div>

✅ works · 🟡 partial · ⚪ not measured · 🔴 blocked

Measured on one `CPH2207EEA` (unit `mb014`), kernel `7.3.9-g8ff23829dc69` (branch `mb014-bringup`, `2026-12-20`), Debian 13 (`trixie`) rootfs on `userdata`, booted via `fastboot boot` from the unlocked ABL. Results do not transfer to other units or models.

## 🧱 Core

| | Area | State | Open |
|---|---|---|---|
| ✅ | Boot, storage | Linux `7.3.9` boots via `fastboot boot`; Debian 13 ext4 rootfs on `/dev/sda11` (`221G`), PID 1 systemd, verified across reboots (`2026-12-20`) | Long soak |
| ✅ | USB | NCM gadget `18d1:d001`, SSH key-only on `172.16.42.1`, rescue route with fixed `172.16.42.2` gateway (`2026-12-20`) | Data-mode persistence after replug |
| ✅ | Fastboot return | 600 s watchdog returns a dead-link boot to fastboot (`#18`); 26 min idle without false trigger (`2026-12-20`) | |
| ✅ | Wi-Fi | QCA6390 `ath11k`; scan `66–71` BSS; WPA2 profile connected (DHCP, `12–33 ms` ping), Wi-Fi-first routing, USB rescue only (`2026-12-20`) | Roaming/soak |
| ✅ | GPU | Adreno 650 GLES2 + dmabuf rendering in `keel`; fences retire clean (`2026-12-20`) | Vulkan |

## 🖥️ Display and input

| | Area | State | Open |
|---|---|---|---|
| ✅ | Display | Native panel `panel-amb655x` on `msm_dpu`, `DSI-1` `1080x2400`, backlight (`#20`) | |
| 🟡 | 90 Hz | `keel.ini` set to `1080x2400@90Hz` (`2026-12-20`) | 10 min DSI stability test |
| ✅ | Touch | `s6sy792` works; event-stack clear fix `197c19905`, owner-confirmed (`#24`) | |

## 🧩 UI (deck / keel / rudder)

| | Area | State | Open |
|---|---|---|---|
| ✅ | UI stack | `deck`, `keel` (wlroots `0.20.2`), `rudder` built natively on device; shell renders on the AMOLED via native DRM (`#24`) | |
| 🟡 | Lockscreen | Removal in progress: boot straight to unlocked home, no idle re-lock | Reboot verification |

## 🔋 Power

| | Area | State | Open |
|---|---|---|---|
| 🔴 | Battery, charging | `/sys/class/power_supply` empty; PM8150B fuel gauge and PM8150L charger nodes missing from the device tree (`#25`) | DTS nodes, driver enable, wall-charger test, deck indicator |

## ⚪ Not measured

Bluetooth, modem, GNSS, NFC, sensors, audio, cameras.
