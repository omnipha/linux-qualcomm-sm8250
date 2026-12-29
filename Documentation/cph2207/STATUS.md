<div align="center">

# 📱 OPPO Find X3 Neo · `CPH2207`

![Model](https://img.shields.io/badge/model-CPH2207EEA%20(OP4F0BL1)-0B8457)
![SoC](https://img.shields.io/badge/SoC-Snapdragon%20865%20(SM8250)-325EA8)
![State](https://img.shields.io/badge/state-bringup%20active-yellow)
![Units](https://img.shields.io/badge/measured%20on-1%20unit-lightgrey)

[⬅ Back to overview](../../README.md) · [🔬 Full measurements](status-details.md)

</div>

✅ works · 🟡 partial · ⚪ not measured · 🔴 blocked

Measured on one `CPH2207EEA` (unit `mb014`), kernel `7.3.9-g626df16b475b` (branch `mb014-bringup`, boot `2026-12-20 19:42`, soak `7d10h00m17s` (`640817.40` s, `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`) as of `2026-12-28T05:42:55Z`, no reboot; acceptance re-measured `2026-12-23T01:39Z`), Debian 13 (`trixie`) rootfs on `userdata`, booted via `fastboot boot` from the unlocked ABL. Results do not transfer to other units or models.

`2026-12-28`: staging was measured unprivileged at `01:13Z-01:16Z` on kernel `7.3.9-g626df16b475b` (unit `mb014`, `CPH2207EEA`) with no reboot (see [bluetooth-firmware-staging.md](bluetooth-firmware-staging.md), `e73e0e87a334`).

## 🧱 Core

| | Area | State | Open |
|---|---|---|---|
| ✅ | Boot, storage | Linux `7.3.9-g626df16b475b` boots via `fastboot boot`; Debian GNU/Linux 13 (`trixie`) ext4 rootfs on `/dev/sda11` (`221G`), PID 1 `/sbin/init` (`systemd`); `apt-get -s upgrade` `rc=0` over `wlp1s0` `metric 400` (`login.defs` `1:4.17.5-0+deb13u1`, `passwd` from `Debian-Security:13/stable-security`) (`#23`, `2026-12-23T01:39Z`; prior reboots `2026-12-20`) | Single-boot soak recorded in [status-details.md](status-details.md) (`2026-12-28 #23` -> `### 2026-12-28 — Refreshed soak and origin sync (2026-12-28T05:42:55Z)`, `7d10h00m17s`, `640817.40` s, `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`; unprivileged read-only scope, system/kernel journal root-gated); `apt` over NCM route NOT met (`usb0` `172.16.42.1/24`, `NO-CARRIER`, `state DOWN`); physical cable replug; real upgrade root-gated |
| ✅ | USB | NCM gadget `18d1:d001`, SSH key-only on `172.16.42.1`, rescue-only `metric 1000` route (`172.16.42.2`); `soft_connect` disconnect/reconnect & DHCP renewal passed (`2026-12-20`). At `2026-12-23T01:39Z`: `172.16.42.1/24` `NO-CARRIER`, `metric 1000 linkdown`, UDC `state=default` | Physical cable replug; live SSH probe on `2026-12-23` requires USB link |
| ✅ | Fastboot return | 600 s boot-time watchdog returns a dead-link boot to fastboot (`#18`); 26 min idle without false trigger (`2026-12-20`). At `2026-12-23T01:39Z`: `mb014-net-watchdog.service` `inactive (dead)` since `1970-01-01`, Main PID `297` `status=0/SUCCESS` | Post-boot watchdog disarmed once healthy (not active after boot) |
| 🟡 | pstore | `/sys/fs/pstore` mounted (`pstore`, `rw,relatime`), `/sys/module/ramoops` present, `ramoops-1` in `/proc/consoles`, DTS `ramoops@b0000000` (`0x400000`, `record/console/ftrace 0x40000`, `pmsg 0x200000`, `no-map`) (`#19`, `2026-12-23T01:39Z`); warm-panic recovery passed earlier at `7.3.9-g03e7c126e8fe` (`2026-12-20`) | Warm-panic persistence not re-measured on `7.3.9-g626df16b475b` (reboot-gated); `CONFIG_PSTORE_FTRACE` unset (`ftrace-size` unused) |
| ✅ | Wi-Fi | QCA6390 `ath11k`; scan `66–71` BSS; WPA2 profile connected, reboot-persistent, `metric 400` default route (`2026-12-20`) | Roaming/soak |
| ⚪ | Bluetooth | `uart6` (`serial@998000`) + `qcom,qca6390-bt` serdev DTS landed (`#26`, build-only; device bring-up pending host step); bindings validated (dtschema, DTS unchanged since `2026-12-21`); firmware & `bluez` staged unprivileged ([Documentation/cph2207/bluetooth-firmware-staging.md](bluetooth-firmware-staging.md), `e73e0e87a334`) | Root install into `/lib/firmware/qca`, `bluez` install, `fastboot boot`, `hci0`/rfkill verification (pending root / external host) |
| ✅ | GPU | Adreno 650 GLES2 + dmabuf rendering in `keel`; post-root `a650_sqe.fw`/`a650_gmu.bin` loaded, zero faults/hangchecks (`2026-12-20`) | Vulkan |
| 🟡 | Host `tmpfs`/OOM guard | Docs-only (`#30`, `2026-12-29`): supervisor reclaimed `4.8G` of stale `/tmp` build trees (`/tmp` `4.9G -> 110M`, live `134.1M`/`5.6G`, no data loss); disk-backed build path (`O=/var/tmp/mb014-build/...`) and cross-references recorded ([tmpfs-oom-guard.md](tmpfs-oom-guard.md)) | Root-gated hardening proposed, not applied: `openclaw-gateway.service` `MemoryHigh`/`MemoryMax`/`OOMScoreAdjust`, optional `user-10000.slice` cap, `tmp.mount` size cap, `tmpfiles.d` `2d` rule ([status-details.md](status-details.md), `2026-12-29 #30`) |

## 🖥️ Display and input

| | Area | State | Open |
|---|---|---|---|
| ✅ | Display | Native panel `panel-amb655x` (`AMB655XL08`, `oppo,amb655xl08`) on `msm_dpu` (`mdss`, `mdss_dsi0`, `mdss_dsi0_phy`), `card1-DSI-1` `1080x2400`, `fb0` -> `ae01000.display-controller/graphics/fb0`, `card1-Writeback-1`, `renderD128`, backlight, `androidboot.panel_err=0` (`#20`, `2026-12-23T01:39Z`) | Acceptance names `/dev/dri/card0`, which does not exist; measured `msm_dpu` node is `/dev/dri/card1` (`by-path/platform-ae01000.display-controller-card`). `2026-12-28` read-only check ([status-details.md](status-details.md), `2026-12-28 #28`, superseding `2026-12-28 #20`): panel blanked (`card1-DSI-1` `connected`/`disabled`/`dpms=Off`, `bl_power=4`, `brightness=400`, `actual_brightness` `EINVAL`, `fb0/blank=4`, mtime `2026-12-21 18:20:49.93 +0000`) by `mb014-screen-blank.service` (`AddIdleWatch(300000)` -> `org.gnome.ScreenSaver.SetActive(true)`, resume only via `AddUserActiveWatch` `WatchFired` on root-only `deck` session bus; `deck` itself has `idle-delay=0`, `idle-activation-enabled=false`). Unblank recovery & durable fix (recommend masking `mb014-screen-blank.service`) root-gated, not applied; visual/camera confirmation & `gpio61`/`gpio8` check pending. `2026-12-29` `#28`: failure analysis, live sysfs delta (`dpms=On`/`enabled`/`bl_power=0`/`actual_brightness=400`, `fb0/blank=4`), and unexecuted fixed blank-only proposal + rollback in [screen-blank-resume-fix.md](screen-blank-resume-fix.md) |
| 🟡 | Console | Text console measured: `console=tty0 fbcon=nodefer`, `/proc/consoles` lists `tty0` (and `ramoops-1`), `fb0` -> `ae01000.display-controller/graphics/fb0` (`#19`, `2026-12-23T01:39Z`) | `2026-12-28` read-only re-measurement ([status-details.md](status-details.md), `2026-12-28 #19`): `tty0`/`fb0`/`fbcon`/`pstore` mount confirmed (`/sys/module/fbcon` absent, built into `/sys/module/fb`; `pstore` contents `Permission denied` unprivileged); panel blanked (`fb0/blank=4`, see `2026-12-28 #28`); initramfs status screen not measured; any panel-visual confirmation owner-gated |
| ✅ | 90 Hz | `keel.ini` `1080x2400@90Hz`; two 10-min DSI stability runs passed with `0` new errors (`2026-12-20`) | |
| ✅ | Touch | `s6sy792` works; event-stack clear fix `197c19905`, owner-confirmed (`#24`) | |

## 🧩 UI (deck / keel / rudder)

| | Area | State | Open |
|---|---|---|---|
| ✅ | UI stack | `deck`, `keel` (wlroots `0.20.2`), `rudder` built natively on device; shell renders on the AMOLED via native DRM (`#24`) | `2026-12-28` read-only check ([status-details.md](status-details.md), `2026-12-28 #24`): `omnipha-ui.service`/`seatd.service` active; no new visual observation on this boot because panel is blanked per `2026-12-28 #28` (root-gated unblank pending; `2026-12-20` rendering result unchanged); touch stays closed |
| ✅ | Lockscreen | Removed persistently (`deck --unlocked` + compiled gschema override); reboot + 10-min idle verified unlocked (`2026-12-20`) | |

## 🔋 Power

| | Area | State | Open |
|---|---|---|---|
| 🟡 | Battery, charging | `bq28z610-0` (`i2c16@0x55`), full `mp2650` driver (`mp2650-charger`, `i2c5@0x5c`, read-only probe; device verification pending), `mps,mp2650.yaml` binding landed, `battery` 2S design node & one-way `power-supplies` pairing done (device verification pending), read-only `pm8150b-charger` (`qcom,monitor-only`); `da9313@0x68` audited; `upower` + `deck` icon & `%` label live (`#25`); HEAD battery stack built (device verification pending); bindings validated (dtschema) | Wall-charger swap, `deck` `PENDING_CHARGE` (audited binary staged, root install pending), `mp2650`/DT device verification; acceptance paths ([Documentation/cph2207/battery-acceptance-paths.md](battery-acceptance-paths.md), `a95ef196e83e`): `/sys/class/power_supply/battery` and `/sys/class/power_supply/usb` absent on this unit, real nodes are `bq28z610-0`, `mp2650-charger`, `pm8150b-charger` |

## 🔊 Audio

| | Area | State | Open |
|---|---|---|---|
| ⚪ | Audio | DTS-present / device-unverified (`#29`, host-only): `&adsp` (`qcom/sm8250/oppo/cph2207/adsp.mbn`, `memory-region = <&adsp_mem>` at `0x91b00000`), `&i2c15` (`i2c@884000`), `&wsamacro`/`&rxmacro`/`&txmacro`, `&swr0`/`&swr1`/`&swr2`, and `&sound` (`qcom,sm8250-sndcard`, `OPPO-Find-X3-Neo-CPH2207`, `mm1`-`mm3` frontend links) enabled; `CONFIG_SND_SOC_AK4375=m` set (`CONFIG_QCOM_Q6V5_PAS=m` verified sufficient, `CONFIG_QCOM_Q6V5_ADSP` unset); `CHECK_DTBS=y` / `dt-validate` `0` findings ([status-details.md](status-details.md), `2026-12-28 #29`) | **Device-unverified / firmware-gated:** `adsp.mbn` absent from `/lib/firmware/qcom/sm8250/oppo/cph2207/` (ADSP cannot start); `#28` blanked-panel gate active (`card1-DSI-1` `disabled`/`dpms=Off`, `bl_power=4`, `fb0/blank=4`, root-gated unblank pending); codec/amp children (`ak4375@10`, `tfa98xx@34`/`@35`, `fsa4480@42`, `wsa881x` x2, `wcd_rx`/`wcd_tx`, `wcd938x`) and backend `*-dai-link` nodes stay `disabled` pending stock `dtb12`/`dtbo26` GPIOs, supplies, port mappings, and `ak4376` driver support (`ak4375.c` rejects `DEVICEID_AK4376A`) |

## ⚪ Not measured

Modem, GNSS, NFC, sensors, cameras.
