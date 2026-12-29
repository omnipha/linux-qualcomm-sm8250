# OPPO Find X3 Neo (`CPH2207`) - Full measurements

[< Back to overview](STATUS.md)

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted).
Kernel target: Linux `7.3.9-gabe7c4146cb5` (branch `mb014-bringup`, base commit `abe7c4146`).
Nothing in this document claims unmeasured hardware works.

## 2026-12-20 — Fastboot `boot` hardware test (no partition flashing)

- **Flash state**: unchanged (per prior readback on 2026-12-20): stock
  `lun4-abl.bin`, `ocdt_unlock.img` (`Project=20828`, `Dtsi=20828`), restored
  `lun4-boot.bin` header, stock `lun4-vbmeta.bin`, stock `lun4-dtbo.bin`.
- **Fastboot state (pre-test)**: responsive after physical power-cycle
  (`18d1:d00d`, `devnum=74`, `product: kona`, `unlocked: yes`,
  `variant: SM8 UFS`, `battery-voltage: 4202`). All `fastboot` calls ran with
  `timeout 60` and no pipes.
- **Images tested (`boot-dtsi-osver-avb-96m-noearlycon.img`, `100663296` B)**:
  - `usb-ssh`: SHA-256
    `856705e0a19ec558d21ef31f1e7f5c9263102cdfc79680223e37b0d7cef63774`
    (`hdr_v2`, `os_ver=12.0.0/2024-08`, `ksz=13312042`, `rsz=10326370`,
    `dtb=116816`, `AVBf v1.0` `orig_sz=23769088`, `vb_sz=448`, `AVB0 algo=0
    flags=0`, `earlycon=` stripped).
  - `test-panic`: SHA-256
    `c3f88ca4532d70ea8af819c8411352420fafb3f5bd784b7ddce6fd6461f6ea90`
    (identical header/DTB/AVB/cmdline except `rsz=10325606`,
    `orig_sz=23764992`).

### Measured sequence (`2026-12-20 13:28–13:32 CET`)

| # | ABL session (`devnum`) | Time (CET) | Action / variant | Fastboot result | USB / host observation |
|---|---|---|---|---|---|
| 1 | A (`74`, fresh) | `13:28:07..09` | `fastboot boot` `usb-ssh` | `Sending OKAY [2.491s]`, `Booting OKAY [0.192s]` (`rc=0`) | Zero disconnect in `journalctl -k` (`13:24:15..13:31:09`); no `18d1:d001`/new USB/netdev over 153 s; `getvar product` = `kona` (`0.016s`) at `13:30:42` |
| 2 | A (`74`, 2nd) | `13:30:58..31:00` | `fastboot boot` `test-panic` | `Sending OKAY [2.658s]`, `FAILED (Failed to load/authenticate boot image: Load Error)` (`rc=1`) | Still `devnum=74`; `getvar product` = `kona` (`0.016s`) |
| 3 | A (`74`, 3rd) | `13:31:20..22` | `fastboot boot` `usb-ssh` (repeat of #1) | `Sending OKAY [2.580s]`, `FAILED (Failed to load/authenticate boot image: Load Error)` (`rc=1`) | Still `devnum=74`; `getvar product` = `kona` (`0.016s`) |
| 4 | A -> B | `13:31:34..40` | `fastboot reboot bootloader` | `OKAY [0.001s]` (`rc=0`) | Disconnect `74` at `13:31:34`, re-enumerated `75` (`18d1:d00d`) at `13:31:40` |
| 5 | B (`75`, fresh) | `13:31:46..49` | `fastboot boot` `test-panic` | `Sending OKAY [2.444s]`, `Booting OKAY [0.167s]` (`rc=0`) | Zero disconnect over 15 s (`journalctl -k` silent after `13:31:40`); `getvar product` = `kona` (`0.016s`) at `13:32:04` |

### Findings

- **No Linux boot reached**: neither `usb-ssh` nor `test-panic` disconnected
  USB `18d1:d00d`, enumerated `18d1:d001` NCM, or brought up a network link;
  `uname -a`, `/proc/cmdline`, and `dmesg` were not captured. Monitoring for
  attempt #1 stopped at 153 s (rather than 600 s) once `getvar product`
  confirmed ABL had stayed in the live Fastboot command loop.
- **One-shot stateful `Load Error` per ABL session (measured)**: on stock
  `lun4-abl.bin` + `ocdt_unlock.img`, the **first** `fastboot boot` of a fresh
  ABL session returns `Booting OKAY [0.167–0.192s]` and stays in Fastboot
  without disconnecting USB; **every subsequent** `fastboot boot` in that same
  session — even the byte-identical image — returns
  `Failed to load/authenticate boot image: Load Error`. Running
  `fastboot reboot bootloader` cleanly resets the session in 6 s.
- **Likely abort site (hypothesis, unverified without UART/panel)**: returning
  `Booting OKAY` without tearing down USB is consistent with the offline
  `orig.efi` disassembly prediction for `0x2d700`
  (`Error: Board Dtbo blob not found`, `EFI_NOT_FOUND`), because stock
  `lun4-dtbo.bin` carries only `oplus,dtsi_no = <0x4ea7>` (`20135`) while
  `ocdt_unlock.img` sets `Dtsi=20828` and `qcom,pmic-id` is absent so exact DTB
  matching (`0x3062c`) does not fire.
- **Device state left after test**: live Fastboot (`18d1:d00d`, `devnum=75`,
  `product: kona`; session B already consumed its first boot attempt, so run
  `fastboot reboot bootloader` before the next `fastboot boot`).

### Next step (requires explicit flashing approval)

Flash `vbmeta-disabled.img` (`flags=3`) and `dtbo-20828.img` to satisfy the
`20828` DTBO lookup while keeping `ocdt_unlock.img` Fastboot access, then run
`fastboot reboot bootloader` and retry `fastboot boot` with
`usb-ssh/boot-dtsi-osver-avb-96m-noearlycon.img`.

## 2026-12-20 (13:39–13:51 CET) — Flashed `dtbo-20828` + `vbmeta-disabled` and retried `fastboot boot`

Owner pre-approved flashing `dtbo` and `vbmeta` only (backups verified). All
`fastboot` calls ran with `timeout -k 2 60` and no pipes.

- **Pre-flash Fastboot state**: rebooted from `devnum=75` (`13:39:06`) into
  `devnum=76` (`18d1:d00d`, `13:39:12`); `product: kona`, `unlocked: yes`,
  `variant: SM8 UFS`, `battery-voltage: 4246` (`4247` in `getvar all`),
  `hw-revision: 20001`, `is-userspace: no`, `kernel: uefi`,
  `max-download-size: 805306368`, `logical-block-size: 0x1000`,
  `erase-block-size: 0x1000`.
- **Slot / partition metadata (`devnum=76`)**:
  - `getvar current-slot`: `FAILED (remote: 'GetVar Variable Not found')`
  - `getvar slot-count`: `FAILED (remote: 'GetVar Variable Not found')`
    (non-A/B layout).
  - `partition-type:dtbo: raw`, `partition-size:dtbo: 0x1800000` (`25165824` B;
    prior GPT backup audit: LUN 4 offset `0x1976a000`).
  - `partition-type:vbmeta: raw`, `partition-size:vbmeta: 0x10000` (`65536` B;
    prior GPT backup audit: LUN 4 offset `0x1975a000`).
  - Fastboot `getvar` does not expose LUN/LBA start offsets.
- **Flashed partitions (no other partitions modified)**:
  - `dtbo` <- `dtbo-20828.img` (`25165824` B, SHA-256
    `fe2a09e6d7b2d1a70128d246c6c24cfca5d6da69d25b68ebbd9800866d9c2e42`):
    `Sending 'dtbo' (24576 KB) OKAY [0.656s]`, `Writing 'dtbo' OKAY [0.103s]`,
    total `0.837s` (`rc=0`, `13:39:25..26 CET`).
  - `vbmeta` <- `vbmeta-disabled.img` (`4096` B, `AVB0 flags=3`, SHA-256
    `fd1cac764ef971200a5b955631e12eaa6695d4c626fa1ea4685009723d60b604`):
    `Sending 'vbmeta' (4 KB) OKAY [0.004s]`, `Writing 'vbmeta' OKAY [0.001s]`,
    total `0.086s` (`rc=0`, `13:39:26 CET`).
- **Images boot-tested (staged kernel `7.3.9-gabe7c4146cb5`, pinned `abe7c4146`)**:
  - `usb-ssh/boot-dtsi-osver-avb-96m-noearlycon.img` (`100663296` B, SHA-256
    `856705e0a19ec558d21ef31f1e7f5c9263102cdfc79680223e37b0d7cef63774`).
  - `boot-dtsi-osver-avb-96m-noearlycon-pw.img` (`100663296` B, SHA-256
    `66792c674967c4a9acc6f573070765e92ad68f949dd7100b710486a672310e2e`):
    repacked from `usb-ssh` with `--osver --dtsi both --no-earlycon --reboot
    panic_warm --avb-96m` (`reboot=panic_warm` matches stock `lun4-boot.bin`
    and `kernel/reboot.c` `strncmp(str, "panic_", 6)`, whereas bare
    `reboot=panic` only sets x86 `reboot_type = 'p'`).

### Measured sequence (`2026-12-20 13:39–13:51 CET`)

| # | ABL session (`devnum`) | Time (CET) | Action | Result | USB / host observation |
|---|---|---|---|---|---|
| 1 | `75 -> 76` | `13:39:06..12` | `fastboot reboot bootloader` | `OKAY [0.001s]` (`rc=0`) | Re-enumerated `18d1:d00d` `devnum=76` |
| 2 | `76` | `13:39:25..26` | `flash dtbo`, `flash vbmeta` | `dtbo` `0.837s`, `vbmeta` `0.086s` (`rc=0`) | Stayed `devnum=76`; `current-slot`/`slot-count` absent |
| 3 | `76 -> 77` | `13:39:32..38` | `fastboot reboot bootloader` | `OKAY [0.001s]` (`rc=0`) | Disconnect `76` (`13:39:32`) -> re-enumerated `77` (`13:39:38`); `getvar product` = `kona` (`0.016s`) |
| 4 | `77` (fresh) | `13:39:41..44` | `fastboot boot` `usb-ssh` | `Sending OKAY [2.472s]`, **`Booting OKAY [0.093s]`** (`rc=0`) | Zero disconnect in `journalctl -k` over 600 s (`13:39:41..13:49:42`); no `18d1:d001`/new netdev (`lo`, `virbr0`, `wlo1` only); `getvar product` = `kona` (`0.016s`) at `13:49:46` |
| 5 | `77 -> 78` | `13:49:57..50:03` | `fastboot reboot bootloader` | `OKAY [0.001s]` (`rc=0`) | Disconnect `77` (`13:49:57`) -> re-enumerated `78` (`13:50:03`); `getvar product` = `kona` (`0.016s`) |
| 6 | `78` (fresh) | `13:50:06..09` | `fastboot boot` `reboot=panic_warm` variant | `Sending OKAY [2.592s]`, **`Booting OKAY [0.092s]`** (`rc=0`) | Zero disconnect in `journalctl -k` over 60 s (`13:50:06..13:51:06`); no `18d1:d001`/new netdev; `getvar product` = `kona` (`0.016s`) at `13:51:06` |

### Findings

- **Blocked — no Linux kernel boot reached**: neither `usb-ssh` nor the
  `reboot=panic_warm` variant disconnected `18d1:d00d`, enumerated
  `18d1:d001` NCM, or brought up a network link; `uname -a`, `/proc/cmdline`,
  and `dmesg` were not captured.
- **Timing shift after flashing**: `Booting OKAY` dropped from `0.167–0.192s`
  (pre-flash) to `0.092–0.093s` (with `vbmeta-disabled.img` `flags=3` +
  `dtbo-20828.img`), consistent with `AVB` verification being skipped, yet ABL
  still returned silently to Fastboot.
- **Offline `abl-orig.fv` root-cause trace (unverified on device without UART)**:
  - `CmdBoot` (`0x283e4..0x283f8`) sends `OKAY` (`Booting OKAY`) **before**
    calling `BootLinux` (`0x2c518`) and **discards its return code**
    (`b 0x283d0`), so any fatal `BootLinux` error returns silently to the live
    Fastboot loop.
  - Inside `BootLinux` (`0x2d3e8..0x2d564`), after `0x31878` selects a `dtbo`
    entry, `0x2d4fc` -> `0x2d51c` calls `ufdt_apply_overlay` on the boot image
    DTB and aborts at `0x2d534..0x2d564` with `0x800000000000000e`
    (`"ApplyOverlay: ufdt apply overlay failed\n"`). Because `dtbo-20828.img`
    entry `[28]` is a clone of stock `dtbo[26]` carrying 73 ColorOS
    `fragment@*` nodes and `__fixups__` while mainline
    `sm8250-oppo-cph2207.dts` lacks `__symbols__`, `ufdt_apply_overlay` cannot
    apply it.
- **Device state left after test**: live Fastboot (`18d1:d00d`, `devnum=78`,
  `product: kona`; session consumed its first boot attempt, so run
  `fastboot reboot bootloader` before the next `fastboot boot`). Persistent
  flash state: `dtbo` = `dtbo-20828.img`, `vbmeta` = `vbmeta-disabled.img`
  (`flags=3`); `abl`, `ocdt`, `boot`, and all other partitions untouched
  (backups verified).

### Next step (requires owner approval)

Test an **empty-overlay `dtbo` entry** for `oplus,dtsi_no = <0x515c>`
(`qcom,board-id = <0x10008 0x00>`, zero `fragment@*` / `__fixups__`) so
`ufdt_apply_overlay` becomes a no-op, or add verified runtime `qcom,pmic-id` to
the boot DTB so `0x3062c` bypasses DTBO overlay completely; alternatively roll
back `dtbo` and `vbmeta` from verified backups via EDL.

## 2026-12-20 (14:08–14:27 CET) — `#21` solved; mainline Linux `7.3.9` booted with USB-C NCM, SSH, `simpledrm`, `tlmm`, and `#18` return

Measured on OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
staged Linux `7.3.9-gabe7c4146cb5` (`#5 SMP PREEMPT Sun Dec 20 02:27:37 CET 2026`,
pinned at `abe7c4146`), `vbmeta` = `vbmeta-disabled.img` (`fd1cac76…b604`,
`AVB0 flags=3`, backups verified). All `fastboot` calls ran with `timeout -k 2 60`
(`30` for `getvar`) and no pipes.

### Root causes resolved

1. **ABL `libufdt` empty-node requirement (`#21`, offline `abl-orig.fv` + measured)**:
   - `ufdt_overlay_do_fixups` (`0x52140..0x521c8` / `0x523b4`) returns `-1`
     unconditionally if **either** `/__symbols__` is absent in the main boot DTB
     **or** `/__fixups__` is absent in the overlay DTBO — even with zero
     fragments.
   - `dtbo-empty-20828.img` (`bcb7749d…0a52`, no `/__fixups__`) + `usb-ssh` boot
     DTB (no `/__symbols__`) still returned `Booting OKAY [0.092s]` silently to
     Fastboot (`devnum=79`).
   - Flashing `dtbo-empty-20828-fixups.img` (`25165824` B, `1` entry, `dtb_sz=273`,
     `total_sz=337`, `oplus,dtsi_no=<0x515c>`, `qcom,board-id=<0x10008 0x00>`,
     empty `__fixups__ {}`, zero `fragment@*`, SHA-256
     `162e36918e4dcdad281a95a2ea387b0225a09e8301b8c01c2c5cc1638a263500`) and
     booting a DTB with empty `__symbols__ {}` (`+20` B) cleared `BootLinux` and
     jumped to the ARM64 kernel entry point (`Booting OKAY [0.131s]`, USB
     disconnect `t+2s`).
2. **TLMM TZ-protected pins reset (`sm8250-oppo-cph2207.dts`)**:
   - With `pinctrl@f100000` enabled and no `gpio-reserved-ranges`, Linux `7.3.9`
     triggered a hard SoC reset in `13–14 s` (ignoring `panic=30`, uncompressed
     `Image`, `nokaslr kpti=off nr_cpus=1 maxcpus=1`, and a minimal `sleep 40`
     `/init`).
   - A 25 s bare-metal ARM64 stub (`cntvct_el0` wait + `PSCI SYSTEM_RESET`
     `0x84000009`) returned in `31 s` (`14:15:00 -> 14:15:31`), proving ABL
     executes the kernel entry cleanly.
   - Binary search across `/soc@0` nodes isolated `pinctrl@f100000`:
     - `min-dtb` (only GIC + timer): stayed up `47 s` (`sleep 40` + boot/reset).
     - `b3` (`gcc`/`ipcc`/`hwlock`/`tcsr`/`pdc`): stayed up `49 s`.
     - `b4` (`b3` + `spmi` + `pinctrl`): reset in `13 s`.
     - `b5` (`b3` + `spmi` only): stayed up `48 s`.
   - Adding `gpio-reserved-ranges = <28 4>, <40 4>;` on `&tlmm` (matching
     `sm8250-oneplus-common.dtsi` and `sm8250-mtp.dts`) resolved the reset;
     `f100000.pinctrl` bound cleanly to `sm8250-pinctrl`.

### Measured hardware sequence (`2026-12-20 14:08–14:27 CET`)

| Test | `devnum` | Result |
|---|---|---|
| `dtbo-empty-20828.img` + `usb-ssh` | `79` | `Booting OKAY [0.092s]`, stayed in Fastboot (`60 s`) |
| `dtbo-empty-20828-fixups.img` + `boot-syms` (`panic=5`) | `80 -> 81` | USB disconnect `14:10:47` -> Fastboot `14:11:01` (`14 s`) |
| `boot-syms-p30` (`panic=30`) | `82 -> 83` | USB disconnect `14:11:42` -> Fastboot `14:11:55` (`13 s`) |
| `boot-syms-p30-rawimage` (uncompressed `Image`) | `84 -> 85` | USB disconnect `14:13:07` -> Fastboot `14:13:20` (`13 s`) |
| `boot-syms-sleep40` (minimal `sleep 40` `/init`) | `86 -> 87` | USB disconnect `14:13:54` -> Fastboot `14:14:07` (`13 s`) |
| `boot-syms-stub25` (bare-metal 25 s + PSCI reset) | `88 -> 89` | USB disconnect `14:15:00` -> Fastboot `14:15:31` (**`31 s`**) |
| `boot-syms-sleep40-safe` (`nokaslr kpti=off nr_cpus=1 maxcpus=1`) | `90 -> 91` | USB disconnect `14:15:59` -> Fastboot `14:16:12` (`13 s`) |
| `boot-syms-min-dtb` (GIC + timer only, `sleep 40`) | `92 -> 93` | USB disconnect `14:16:52` -> Fastboot `14:17:39` (**`47 s`**) |
| `boot-syms-coreusb` (`usb-ssh`, 39 non-core nodes disabled) | `94 -> 95` | USB disconnect `14:18:13` -> Fastboot `14:18:26` (`13 s`) |
| `boot-syms-b1` (25 core nodes, no fb/ramoops/smmu/usb) | `96 -> 97` | USB disconnect `14:18:53` -> Fastboot `14:19:07` (`13 s`) |
| `boot-syms-b2` (9 core nodes: gcc/ipcc/hwlock/tcsr/pdc/spmi/pinctrl/wdt/rsc) | `98 -> 99` | USB disconnect `14:19:29` -> Fastboot `14:19:43` (`13 s`) |
| `boot-syms-b3` (`gcc`/`ipcc`/`hwlock`/`tcsr`/`pdc`) | `100 -> 101` | USB disconnect `14:20:04` -> Fastboot `14:20:53` (**`49 s`**) |
| `boot-syms-b4` (`b3` + `spmi` + `pinctrl`) | `102 -> 103` | USB disconnect `14:21:15` -> Fastboot `14:21:29` (`13 s`) |
| `boot-syms-b5` (`b3` + `spmi` only) | `104 -> 105` | USB disconnect `14:22:03` -> Fastboot `14:22:51` (**`48 s`**) |
| `boot-syms-no-tlmm-usbssh` (full DTB minus `pinctrl@f100000`) | `106 -> 107` | **`18d1:d001` NCM in `2 s`** (`OPPO`/`mb014-test`), DHCP `172.16.42.2/24`, route-guarded SSH OK |
| Controlled panic (`panic=5`, `echo c > /proc/sysrq-trigger`) | `107 -> 108` | Auto-returned to Fastboot in `13 s` (`14:24:41 -> 14:24:53`) |
| `boot-syms-tlmm-28-40` (full DTB + `gpio-reserved-ranges = <28 4>, <40 4>;`) | `109 -> 110` | **`18d1:d001` NCM in `2 s`**, route-guarded SSH OK, `f100000.pinctrl` bound to `sm8250-pinctrl`, `/sys/fs/pstore` empty |
| `/usr/bin/reboot-mode bootloader` over SSH | `110 -> 111` | Auto-returned to Fastboot in `8 s` (`14:25:52 -> 14:25:59`) |
| `boot-syms-tlmm-nomap-pw` (`no-map;` + `reboot=panic_warm` + panic) | `112 -> 117` | Panic returned in `19 s` (`113 -> 114`); re-boot `116` showed `/sys/fs/pstore` **still empty**; normal `reboot-mode bootloader` returned in `8 s` (`117`) |

### Verified subsystems (measured on `CPH2207`, `7.3.9-gabe7c4146cb5`, `2026-12-20`)

- **Core / SMP / RAM**: `SMP: Total of 8 processors activated`, `KASLR enabled`,
  `MemTotal: 11687420 kB` (`11413 MiB`).
- **USB-C NCM & SSH (`#10`, `#8`, `#9`)**: `a600000.usb` (`dwc3` + `hsphy` +
  `libcomposite`/`u_ether`/`usb_f_ncm`), `18d1:d001` (`OPPO`/`mb014-test`/`mb014-test`),
  `172.16.42.1/24` <-> `172.16.42.2/24`, key-only `dropbear` via route-guarded
  `run-hw-test.sh ssh-check` verified.
- **Simplefb / console (`#19`)**: `simpledrm 1.0.0` on `9c000000.framebuffer`,
  `fb0: 1080,2400`, `stride=4320`, `32 bpp`, `vtcon1` (`frame buffer device`,
  `bind=1`), `Console: switching to colour frame buffer device 135x150`.
  (Visual panel inspection not performed remotely.)
- **PMIC / SMMU / WDT / PON / TLMM**: `spmi_pmic_arb c440000.spmi` v5
  (`0x50010000`), `arm-smmu` `3da0000` (6 groups, 5 CBs) and `15000000` (87 groups,
  74 CBs), `/dev/watchdog0` (`17c10000.watchdog`), `/sys/class/reboot-mode/qcom-pon`
  (`panic_mode=bootloader`), `f100000.pinctrl` (`sm8250-pinctrl` with
  `gpio-reserved-ranges = <28 4>, <40 4>;`).
- **Automatic Fastboot return (`#18`)**: verified for both
  `/usr/bin/reboot-mode bootloader` (`8 s`) and controlled kernel panic
  (`panic=5`, `13 s` default / `19 s` with `reboot=panic_warm`).
- **`pstore` / `ramoops` (`#19`, partial — persistence NOT working yet)**:
  `ramoops: using 0x400000@0xb0000000, ecc: 0` registered cleanly (both with and
  without `no-map;`), **but `/sys/fs/pstore` was empty after both panics**
  (default `PSCI_0_2_FN_SYSTEM_RESET` without `no-map;`, and `reboot=panic_warm`
  with `no-map;`). Likely cleared or unpreserved across ABL/XBL reset; needs
  follow-up before closing `#19`.
- **Display metadata captured for `#20`**: `/proc/cmdline` reports
  `msm_drm.dsi_display0=qcom,mdss_dsi_oplus20828samsung_amb655x_1080_2400_cmd:`,
  `androidboot.hw_version=0`, `androidboot.rf_version=10`,
  `androidboot.prj_version=20828`, `androidboot.platform_id=356`
  (`androidboot.serialno=<redacted>`).
- **Non-fatal notes seen in `dmesg`**:
  - `model` reads `Qualcomm Technologies, Inc. kona MTP` because
    `dtbo-empty-20828-fixups.img` carries those root props (can be omitted from
    the empty overlay later to preserve `OPPO Find X3 Neo`).
  - `[Firmware Bug]: Kernel image misaligned at boot, please fix your bootloader!`
  - `psci: [Firmware Bug]: failed to set PC mode: -3`
  - `cpufreq-dt: failed register driver: -17` (`cpufreq-epss` already registered)
  - `platform 3370000.codec: deferred probe pending: va_macro: unable to get macro clock`
  - Note: `sm8250-oppo-cph2207.dtb` needs `gpio-reserved-ranges = <28 4>, <40 4>;`
    (added to `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`) and empty
    `/__symbols__ {}` in the packaged boot DTB to pair with
    `dtbo-empty-20828-fixups.img`.

### Device state left after test

Live Fastboot (`18d1:d00d`, `devnum=117`, `product: kona`). Persistent flash state:
`dtbo` = `dtbo-empty-20828-fixups.img` (`162e3691…3500`), `vbmeta` =
`vbmeta-disabled.img` (`fd1cac76…b604`, `flags=3`); `abl`, `ocdt`, `boot`, and all
other partitions untouched (backups verified).

## 2026-12-20 (14:38–14:51 CET) — Clean HEAD builds, `#18` suite, and `#19` `pstore` + `tty0`/`fb0` verified

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted).
Persistent flash unchanged: `dtbo` = `dtbo-empty-20828-fixups.img`
(`162e3691…3500`), `vbmeta` = `vbmeta-disabled.img` (`fd1cac76…b604`, `flags=3`),
backups verified. All `fastboot` calls ran with `timeout -k 2 30` (`60` for
`fastboot boot`) and no pipes.

### Packaging & build verification (`860bb380d` and `03e7c126e`)

- Updated host scripts `pack-boot.sh` and `repack-boot-variant.sh` to inject
  empty `/__symbols__ {}` automatically and default to
  `console=tty0 fbcon=nodefer ignore_loglevel clk_ignore_unused pd_ignore_unused panic=5 oops=panic reboot=panic_warm qcom_pon.panic_mode=bootloader`
  (first clean rebuild at `860bb380d` used `panic=5` without `reboot=panic_warm`;
  final build at `03e7c126e` added `no-map;` to `ramoops@b0000000` and
  `reboot=panic_warm` to default cmdline).
- `dtbs_check`: unavailable on this host (`dt-doc-validate` / `dtschema` not
  installed). `make ARCH=arm64 LLVM=1 W=1 qcom/sm8250-oppo-cph2207.dtb` exited
  `0` with **0 warnings** in `sm8250-oppo-cph2207.dts` (3 pre-existing warnings
  in `sm8250.dtsi` and `pm8150b.dtsi`).
- Clean HEAD `860bb380d` (`7.3.9-g860bb380dc11 #6 SMP PREEMPT`):
  - `usb-ssh`: `7dea41dc742b8da7f35fc96ef8d00909321bee0e776a9c49363dc84576333e79`
  - `test-fail`: `7b9a7dcbb1d277e8d0c3faad7d5ef4bcf4c1887e1ad9f14496a55ddb38865979`
  - `test-hang`: `a9e728893d4495683884dd5d4e4a8625acd31affe8b7cf8a69775f5fc48a72c1`
  - `test-panic`: `8cf1e8e7e27d193262b1e1629460d700eb959c5192b0d72d91dcbc93f16ae6bd`
- Final HEAD `03e7c126e` (`7.3.9-g03e7c126e8fe #7 SMP PREEMPT`, adds `no-map;` on
  `ramoops@b0000000`):
  - `usb-ssh`: `b3609943d7b6311ffa9e02cffe7227a865f9738251a915cfa8940a43dcde6d3f`

### Measured `#10`/`#8`/`#9`, `#18`, and `#19` results

| Check | Build / commit | `devnum` | Measured result |
|---|---|---|---|
| Clean `usb-ssh` (`#10`/`#8`/`#9`) | `7.3.9-g860bb380dc11` | `118 -> 119` | `18d1:d001` NCM (`OPPO`/`mb014-test`), `enx4632755c9a8a`, route-guarded SSH OK, `NPROC=8`, `11413 MiB` RAM, `f100000.pinctrl -> sm8250-pinctrl`, `panic=5`, `PANIC_MODE=bootloader`, `MODEL=Qualcomm Technologies, Inc. kona MTP` (DTBO override drift) |
| `tty0` / `fb0` / `vcs1` (`#19`) | `7.3.9-g860bb380dc11` | `119` | `fb0`: `1080,2400`, `stride=4320`, `32 bpp`, `vtcon1` (`bind=1`), `578920` / `10368000` non-zero bytes; `/dev/vcs1` shows `"SSH (key-only) ready on port 22; safety reboot-bootloader in 600s"` + kernel log lines; writing to `/dev/tty0` changed `/dev/fb0` SHA-256 (`71bd5d13…` -> `694747c0…`); `/sys/class/graphics/fb0/blank` reads `4`; visual panel check still pending |
| `600 s` safety timer (`#18`) | `7.3.9-g860bb380dc11` | `119` | Packed `/init` lines `16–23`, `39–44` invoke `do_reboot_fastboot` -> `/usr/bin/reboot-mode bootloader`; PID `124` (`sleep 600`) confirmed running (not waited 10 min) |
| `reboot-mode bootloader` (`#18`) | `7.3.9-g860bb380dc11` | `119 -> 120` | Auto-returned to `18d1:d00d` in `7 s` |
| `test-fail` (`#18`) | `7.3.9-g860bb380dc11` | `121 -> 122` | `disc_to_ret=8 s`, `total=13 s` -> `18d1:d00d` |
| `test-panic` (`#18`) | `7.3.9-g860bb380dc11` | `123 -> 124` | `panic=5`: `disc_to_ret=13 s`, `total=19 s` -> `18d1:d00d` |
| `test-hang` (`#18`) | `7.3.9-g860bb380dc11` | `125 -> 126` | `watchdog0`: `disc_to_ret=43 s`, `total=49 s` -> `18d1:d00d` |
| `pstore` after `test-hang` | `7.3.9-g860bb380dc11` | `2` | `/sys/fs/pstore` empty (cold reset path without `reboot=panic_warm`) |
| Raw DRAM sentinel probe (`reboot-mode bootloader`) | `7.3.9-g860bb380dc11` + `no-map;` | `2 -> 5` | `0x9fff7000` holds live XBL/UEFI kbootlog (`"project = 20828"`); `0x9e300100` (`0x1234cafe`) became `0xffffffff` after cold `PSCI_0_2_FN_SYSTEM_RESET` |
| `pstore` + sentinel (`reboot=panic_warm` + `no-map;`, **no** extra `reboot bootloader`) | `7.3.9-g860bb380dc11` + `no-map;` | `7 -> 8 -> 9` | `0x9e300100` (`0xdead5eed`) and `0xb03ff000` (`0xbeef1234`) preserved; `console-ramoops-0` (`29472`–`29518` B), `dmesg-ramoops-0` (`30658` B), `pmsg-ramoops-0` (`20` B) persisted |
| Final `pstore` confirmation (`03e7c126e`) | `7.3.9-g03e7c126e8fe` | `11 -> 12 -> 13` | `f100000.pinctrl -> sm8250-pinctrl`, `ramoops@b0000000` `nomap non-reusable`; controlled panic returned in `18 s` (`devnum=12`); direct boot from warm Fastboot recovered `console-ramoops-0` (`29472` B, `Linux version 7.3.9-g03e7c126e8fe`), `dmesg-ramoops-0` (`30658` B), and `pmsg-ramoops-0` (`19` B: `MB014_03E7_PMSG_OK`) |
| Final return | `7.3.9-g03e7c126e8fe` | `13 -> 14` | `/usr/bin/reboot-mode bootloader` -> live Fastboot (`18d1:d00d`, `devnum=14`, `product: kona`) |

### Key `#19` finding

Both `no-map;` on `ramoops@b0000000` (`03e7c126e`) **and** `reboot=panic_warm`
(matching stock `lun4-boot.bin`) are required for `pstore` persistence across
panic on `CPH2207`. **Do not** run `fastboot reboot bootloader` between the warm
panic return and the next `fastboot boot`: `fastboot reboot bootloader` issues a
cold reset that clears DRAM (`0xffffffff`). The warm Fastboot session entered
after `panic_warm` accepts `fastboot boot` directly. (Earlier `console-ramoops-0`
also recorded `[   12.084162] Reboot failed -- System halted` at `t=12 s` before
the warm reset completed at `t=13 s`.)

### Notes & device state

- `psci: [Firmware Bug]: failed to set PC mode: -3` is harmless (`NOT_SUPPORTED`
  on Qualcomm SM8250 TZ, which supports PC mode only).
- `model` reads `Qualcomm Technologies, Inc. kona MTP` due to root props in
  `dtbo-empty-20828-fixups.img` (non-fatal; can be stripped from the empty
  overlay later).
- Note: `init-usb-ssh.sh` prints status and deferred kernel messages to
  `/dev/tty0` (key-only `dropbear`, no interactive login prompt). Visual panel
  inspection remains pending before closing `#19`.
- Device left in live Fastboot (`18d1:d00d`, `devnum=14`, `product: kona`).
- Next package: `#20` (`AMB655XL08` display bring-up).

## 2026-12-20 (15:28–16:05 CET) — `#23` persistent Debian trixie on UFS + `#24` `keel`/`deck`/`rudder` on `simpledrm`

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted).
Kernel booted: `7.3.9-g03e7c126e8fe #7 SMP PREEMPT Sun Dec 20 14:48:40 CET 2026`
(kernel binary from clean `03e7c126e` paired with `03e7c126e`-based DTB enabling
UFS while leaving `mdss`/`mdss_dsi0` disabled so `simpledrm` stays on
`/dev/dri/card0` and `/dev/fb0`). Persistent flash partitions `abl`, `ocdt`,
`xbl`, `xbl_config`, `vbmeta` (`vbmeta-disabled.img`, `flags=3`), `dtbo`
(`dtbo-empty-20828-fixups.img`), and `boot` were **not** modified; GPT was kept
untouched. Only `userdata` (`/dev/sda11`) was reformatted to ext4 per explicit
owner decision (2026-12-20) after verifying the local stock backup manifests
(`73` non-userdata + `7` boot-critical partitions).

### UFS enablement finding (`sm8250-oppo-cph2207.dts`)

- Enabling `&ufs_mem_hc` and `&ufs_mem_phy` with stock-matched rails
  (`vreg_s4a_1p8` fixed 1.8 V, `vreg_l6a_1p2` 1.2 V, `vreg_l9a_1p2` 1.2 V,
  `vreg_l5a_0p88` 0.88 V, `vreg_l17a_3p0` 2.856–3.008 V) caused a repeatable
  **13 s hard reset** (confirmed with `panic=30`, ruling out a Linux `panic()`
  timeout).
- Bisection isolated the reset inside `ufs_qcom_init()`:
  - Regulators only (`REGS_ONLY_OK`), `ufs_mem_phy` only (`PHY_ONLY_OK`),
    `initcall_blacklist=ufs_qcom_pltform_init` (`UFS_BL_OK`), and `ufs_mem_hc`
    without `ufs_mem_phy` (`HC_ONLY_OK`) all booted cleanly to USB-C NCM.
  - Deleting `interconnects` and `interconnect-names` on `&ufs_mem_hc`
    (`devm_of_icc_get()` returns `NULL`) eliminated the 13 s reset immediately
    and brought up all LUNs on `SAMSUNG KLUEG8UHDB-C2D1` (`1903`).
- `make ARCH=arm64 LLVM=1 W=1 qcom/sm8250-oppo-cph2207.dtb` exited `0` with
  `0` warnings in `sm8250-oppo-cph2207.dts` (2 pre-existing warnings in
  `sm8250.dtsi` and `pm8150b.dtsi`).

### `#23` — Persistent Debian trixie arm64 rootfs on `userdata`

- **Target partition**: `/dev/sda11` (`PARTLABEL="userdata"`,
  `PARTUUID="3bfa18a3-542a-9ec1-6632-6afd8eed68ee"`, `242202128384` B /
  `230981 MiB`, 4096-byte logical blocks).
- **Filesystem**: `mkfs.ext4 -F -b 4096 -L cph2207-debian -O ^metadata_csum_seed,^orphan_file /dev/sda11`
  (`mke2fs 1.47.2`), `59131379` 4 KiB blocks, `14786560` inodes,
  UUID `16535d32-2f49-4483-a5e7-e139c5c1ff5c`. Verified clean with `e2fsck -fn`
  (`10198/14786560` files).
- **Host-built rootfs**: `mmdebstrap` Debian `trixie` (`13.8`) `arm64`,
  `debian-rootfs.tar` (`271M`, SHA-256
  `9cf3097cdeda6b8aff38f2602e8a3b75b6fa63ad25eba9b41f467ae58e1e05c9`), hostname
  `cph2207`, locked root password (`passwd -S root` -> `L`), key-only
  `openssh-server` (`ssh.service`, `ssh.socket` masked), `NetworkManager`
  (with `usb0` unmanaged), `dnsmasq-base` serving `172.16.42.2` on `usb0`,
  `systemd-timesyncd`, static `reboot-mode`.
- **Boot image**: `boot-debian-cph2207.img` (`100663296` B, SHA-256
  `776d33fc9eaf1f04271313901cc1f26e11fe39b46d736887287550eefc8c959b`,
  `hdr_v2`, `os_ver=12.0.0/2024-08`, `oplus,dtsi_no=<0x4ea7 0x515c>`, empty
  `/__symbols__ {}`, `AVBf` 96 MiB footer, `reboot=panic_warm`,
  `root=UUID=16535d32-2f49-4483-a5e7-e139c5c1ff5c`).
  - Note: earlier RAM-loop prototypes (`debian-boot-gz`/`debian-boot-split`)
    silently stayed in Fastboot because their repack reused `verify/dtb` without
    `oplus,dtsi_no=<0x4ea7 0x515c>`.
- **Rescue & boot guards**:
  - Initramfs keeps USB-C NCM (`18d1:d001`, `OPPO`/`mb014-test`) and key-only
    `dropbear` fallback (triggered on `mb014_rescue=1`, missing root,
    `e2fsck rc >= 4`, mount error, or missing `/sbin/init`) plus the `600 s`
    fastboot-return guard for the initramfs stage (`#18`).
  - Debian enables `mb014-net-watchdog.service` (`sysinit.target.wants`), which
    reboots to bootloader via `/usr/local/bin/reboot-mode bootloader` if the USB
    gadget/network/`ssh` port 22 is down for `600 s` at boot, and exits `0`
    once healthy (`5 s` on both measured boots).
- **Verified measurements (boots 1 & 2)**:
  - `switch_root` to `/dev/sda11` at `1.02 s` (`e2fsck -p rc=0`), `t=6 s` NCM
    enumeration (`devnum=52` boot 1, `devnum=55` boot 2).
  - `PID 1 = systemd` (`257.13-1~deb13u1`), `uname -r = 7.3.9-g03e7c126e8fe`,
    `hostname = cph2207`, `systemctl is-system-running = running`.
  - Rootfs size: `221G` total (`296M` used on boot 1, `489M` after `apt` lists
    on boot 2, `210G` free).
  - Persistence across full `reboot-mode bootloader` -> `fastboot reboot bootloader`
    -> `fastboot boot` cycle: `machine-id` (`afa5263e115c4b1d994440f2489dfd23`)
    and `/root/.mb014-boot1-marker` (`Mon Apr 13 19:38:14 UTC 2026`) preserved.
  - `apt-get update` succeeded on both boots over the NCM NAT route once clock
    was synced from host (hardware RTC reports `n/a`, so initial epoch is
    `2026-04-13` and `sqv` rejects signatures until clock sync).
  - Note: after `apt-get install` of UI dependencies, `proc-sys-fs-binfmt_misc.mount`
    and `systemd-binfmt.service` failed (no `CONFIG_BINFMT_MISC`), putting
    `is-system-running` in `degraded` (non-fatal).

### `#24` — Omnipha UI stack (`keel`, `deck`, `rudder`) on Debian / `simpledrm`

- Checked `omnipha/recipes` and `omnipha/builder`: no `deck`/`keel`/`rudder`
  packaging implemented yet.
- Built and installed natively on-device (8 cores, 11 GiB RAM, `2.9G` / `221G`
  total used after builds, `207G` free):
  - Private `wayland 1.24.0` + `wayland-protocols 1.50` in
    `/opt/omnipha/wayland-1.24` (leaving system `libwayland` `1.23.1` intact;
    `keel`'s embedded `wlroots 0.20.2` requires `wayland-server >= 1.24.0` and
    `text-input-unstable-v3` v2 `show_input_panel`).
  - `omnipha/keel` (`59e110d`): `/usr/bin/keel` (`8.4M`, `0.59.0`, embedded
    `wlroots 0.20.2` + `gmobile 0.6.0.beta1` + `gvdb`, RPATH to
    `/opt/omnipha/wayland-1.24/lib/aarch64-linux-gnu`).
  - `omnipha/rudder` (`1e1107e`): `/usr/bin/rudder` (`2.3M`,
    `-Duim=disabled -Dgovarnam=disabled -Dspeech_input=disabled -Ddefault_osk=true`).
  - `omnipha/deck` (`0598b9f`): `/usr/libexec/deck` (`11M`) +
    `/usr/bin/deck-session` (`1.4K`, `-Dcompositor=/usr/bin/keel -Dsearchd=false`).
- **Display measurement on `simple-framebuffer` (`/dev/dri/card0`)**:
  - `seatd` active (`/run/seatd.sock`); `/etc/deck/keel.ini` configures
    `[output:Unknown-1]` `1080x2400`, `scale = 2`, `xwayland = false`.
  - `keel` starts directly on `WLR_BACKENDS=drm WLR_DRM_DEVICES=/dev/dri/card0 WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1 LIBSEAT_BACKEND=seatd`:
    `Output 'Unknown-1' added`, `1080x2400 px, 60.000000 Hz`, `Scale: 2.000000`,
    `Linux dmabuf support unavailable`.
  - Default renderer (`auto`) logs `Software rendering detected` for EGL and
    `ERROR_INCOMPATIBLE_DRIVER` for Vulkan, then falls back cleanly to pixman.
  - `/dev/fb0` SHA-256 changed from
    `f4dd8ce47f7aa66ec0a173f4848b595a7e77c1911f22afc60c6dec9d3730ec6a` to
    `98d5a3173245014cfe131f6f126669b814acbb043d8fa6d275010d8f9f01e263`.
  - `deck` lock screen (`Deck ready after 0.58s`, RSS `157624 KB`) and
    `deck --unlocked` home shell (`0.36s`) both captured cleanly via `grim`
    (`shot-deck.png` `29K`, `shot-deck-unlocked-rudder.png` `22K`).
  - `rudder` (`48140 KB` RSS) acquired `sm.puri.OSK0`, toggled `Visible`
    `false -> true`, mapped `osk` layer surface (`540x200` logical) once
    `org.gnome.desktop.a11y.applications screen-keyboard-enabled=true`, and
    rendered the full `qwerty` Terminal layout (`grim` solo capture `35K`).
- **Remaining `#24` blockers / unmeasured items**:
  - Physical panel visual inspection not performed remotely (pending eyes on panel).
  - Native DRM/KMS AMOLED panel driver (`#20`) pending; running software pixman
    on `simpledrm` (no hardware accel / no `dmabuf`).
  - Touch input unmeasured: `/dev/input`, `/sys/bus/i2c/devices`, and
    `/sys/bus/spi/devices` are empty on `7.3.9-g03e7c126e8fe` (`i2c13` /
    `0xa94000`, stock `dtbo26` `fragment@64` `s6sy792_20135@48` or
    `synaptics20135@20`, and `CONFIG_INPUT_EVDEV` module are not yet wired).
    Note: `i2c13` in `sm8250.dtsi` carries `interconnects`; check whether it
    hits the same `icc_set_bw` reset observed on `ufs_mem_hc`.
  - Full desktop session wiring (`org.gnome.SessionManager`, `PolicyKit1`,
    `org.a11y.Bus`, wallpaper asset `blobs-d.svg`, UPower battery source, and
    auto-start) intentionally deferred until display/touch/keys are wired.
- **Device state left**: live Debian `trixie` (`cph2207`) on `/dev/sda11`,
  reachable over USB-C NCM key-only SSH (`172.16.42.1`).

## 2026-12-20 (16:10–16:40 CET) — `#20` native AMOLED (DVT `L13A`), `icc_set_bw` follow-up, `#24` modules + keys + `i2c13` (`s6sy792@48`)

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, `prj_version=20828`,
serial redacted; backups verified). Persistent flash partitions (`abl`, `ocdt`,
`xbl`, `vbmeta`, `dtbo`, `boot`) and GPT untouched; rollback image
`debian-persistent-boot/boot-debian-cph2207.img` kept untouched. All `fastboot`
calls ran with `timeout 30` (`60` for `fastboot boot`) and no pipes.

### Commits & build verification (`mb014-bringup`)

- `4449b3234`: `drivers/gpu/drm/panel/panel-samsung-amb655x.c` — added optional
  `enable_seq`/`off_seq` hooks on `amb655x_desc` and wired `amb655xl08_enable()`
  (DTBO 26 `post-on-backlight`: HS mode, `34 ms` @ 60 Hz / `24 ms` @ 90 Hz,
  `0x9f 5a 5a`, `0x29`, `0x9f a5 a5`, no `0x13`) and `amb655xl08_off()`
  (`0x29` `20 ms`, `0x28` `22 ms`, `0x10` `120 ms`, no `0x9f`). OnePlus
  `amb655x` behavior is unchanged.
- `760695821`: `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` — switched
  `&display_panel` `vdd-supply` to DVT `&vreg_l13a_3p008` (`pm8150_l13`),
  enabled `&pon_pwrkey` and `gpio-keys` (`pm8150_gpios` 6/7 volume keys), added
  `vreg_l1c_1p8` (`pm8150a_l1`, temporarily `regulator-always-on`), and enabled
  `&gpi_dma1`, `&qupv3_id_1`, and `&i2c13` (`400 kHz`). Kept
  `/delete-property/ interconnects;` on `&ufs_mem_hc` as a safe default.
- `make ARCH=arm64 LLVM=1 W=1 qcom/sm8250-oppo-cph2207.dtb`: `0` warnings in
  `sm8250-oppo-cph2207.dts` (`2` pre-existing warnings in `sm8250.dtsi` and
  `pm8150b.dtsi`).
- Final clean build: `7.3.9-g760695821fe0 #11 SMP PREEMPT Sun Dec 20 16:36:56 CET 2026`.
  Matching `/lib/modules/7.3.9-g760695821fe0` (`17M`, incl. `binfmt_misc`,
  `evdev`, `s6sy761`, `libcomposite`, `u_ether`, `usb_f_ncm`) installed onto
  `/dev/sda11` (prior module directories retained).
- Final boot image: `boot-final-760695821.img` (`100663296` B, SHA-256
  `d100f4891fd2f7d827aed8f9fbfd8458e9dd91d2f85e38b6958579350d2bdcf8`,
  `hdr_v2`, `os_ver=12.0.0/2024-08`, `oplus,dtsi_no=<0x4ea7 0x515c>`, empty
  `/__symbols__ {}`, `AVBf` 96 MiB, `reboot=panic_warm`, `600 s` initramfs +
  Debian `mb014-net-watchdog.service` failsafes).

### Task 1 — `ufs_mem_hc` `icc_set_bw` 13 s hard reset follow-up

- Measured via temporary `ufs_qcom` cmdline parameters (reverted before
  committing `4449b3234`/`760695821`):
  - `icc_mode=2`, `icc_cfg_bw=819200` (`cpu-ufs` alone, full mainline
    `MODE_MAX`, 2.67× stock `dtb12` `307200`): booted cleanly.
  - `icc_mode=1`, `icc_mem_bw=7643136` (`ufs-ddr` alone, `MODE_MAX`): booted
    cleanly.
  - `icc_mode=3` (both paths together at `MODE_MAX` `7643136/819200`), with
    `cph2207-dvt-icc.dtb` and with the original no-MDSS
    `i23-ufs/cph2207-ufs.dtb` (byte-identical DTB to `usb-ssh-ufs-repacked.img`):
    both booted cleanly.
  - Re-booting the exact earlier `i23-ufs/usb-ssh-ufs-repacked.img`
    (`7.3.9-g03e7c126e8fe`, which had reset `3/3` times at `15:31–15:37 CET`):
    booted cleanly in `6 s` with `1d84000.ufshc` bound to all 4 interconnects
    (`qhs_ufs_mem_cfg=409600`, `xm_ufs_mem=2915200`), `dd` read `64 MiB` at
    `462.9 MB/s`.
- A second trial of `usb-ssh-ufs-repacked.img` hit a host/ABL download stall
  after an unsettled `reboot bootloader` (recovered by draining the remaining
  `~64.6 MiB` of the cancelled RAM download buffer; ABL replied `OKAY`).
- Neither `ae00000.display-subsystem` (`qxm_mdp0/1` `avg=1096804 peak=800000`)
  nor `a94000.i2c` (`i2c13` `qup1` interconnects) triggered a reset.
- **Status**: earlier `3/3` 13 s resets are **not** currently reproducible and
  root cause remains unproven (possibly intermittent or boot-state dependent).
  Keeping `/delete-property/ interconnects;` on `&ufs_mem_hc` in
  `sm8250-oppo-cph2207.dts` as a conservative safety default until cold-boot
  root cause is confirmed.

### `#20` — Native AMOLED DSI/DPU (`MSM DRM`) & UI stack

- **EVT vs DVT panel rail root cause**:
  - `head-evt-noicc` (`vdd-supply = <&vreg_l11c_3p0>`, `pm8150a_l11`, 3.0 V):
    `amb655xl08_enable()` HS writes returned `tx_err=0`, then the first BTA
    read `0xea` timed out (`-110`), followed by `0xee`/`0x0a`/`0x51` timeouts
    (`-110`), `enc35 frame done timeout`, `vblank wait timed out`, `panel dead`,
    `devcd1` dumped, and `systemd-backlight@backlight:ae94000.dsi.0.service`
    failed.
  - `head-dvt-noicc` (`vdd-supply = <&vreg_l13a_3p008>`, `pm8150_l13`,
    3.008 V): `0xea=1(0x00)`, `0xee=1(0x00)`, **`0x0a=1(0x9c)`** (exact match
    to stock DTBO 26 `qcom,mdss-dsi-panel-status-value`), **zero**
    `dsi_cmds2buf_tx` / `enc35` / `vblank` / `panel dead` errors, **zero**
    `devcoredump`s, `msm` IRQ `918`, `dsi_isr` `218`.
  - Backlight DCS readback/write verified: `400 -> 800 -> 400`
    (`actual_brightness` tracked `400 -> 800 -> 400`).
  - Minor non-fatal probe message retained: `DSI PLL(0) lock failed,
    status=0x00000000` (+ `clk_core_disable`/`unprepare` WARN at `t=0.51 s`
    during `dsi_phy_driver_probe` orphan reparenting); PLL subsequently locks
    (`dsi0_pll_bit_clk = 522287109 Hz`, `pclk0 = 87047852 Hz`,
    `byte0 = 65285888 Hz`).
- **UI stack on native MSM DRM (`/dev/dri/card1`, `DSI-1`)**:
  - `WLR_RENDERER=auto` fails (no GPU device: Mesa `get_param: -6`,
    `EGL_NOT_INITIALIZED`, Vulkan `ERROR_INCOMPATIBLE_DRIVER`,
    `Linux dmabuf support unavailable`).
  - `WLR_RENDERER=pixman` (`WLR_DRM_DEVICES=/dev/dri/card1`,
    `LIBSEAT_BACKEND=seatd`, `WLR_LIBINPUT_NO_DEVICES=1`): `Output 'DSI-1'
    added`, `68mm x 152mm`, `1080x2400 @ 90 Hz` & `60 Hz` (`current`,
    `scale = 2`). `/etc/deck/keel.ini` and `/etc/keel/keel.ini` updated with
    `[output:DSI-1]`.
  - `keel` (`80684 KB` RSS), `deck` (`156524 KB` RSS, `ready after 0.55s`),
    `rudder` (`48644 KB` RSS) ran cleanly; `grim` captured `1080x2400`
    lockscreen (`28K`). `msm` IRQs rose `918 -> 3411` and `dsi_isr` `218 -> 726`
    with zero DPU/DSI errors.
  - Physical panel visual verification still pending before closing `#20`.

### `#23` & `#24` — Modules, hardware keys, `i2c13`, and touch IC identification

- **Modules & systemd (`#23`)**: `binfmt_misc` loaded automatically from
  `/lib/modules/7.3.9-g760695821fe0`; `systemctl is-system-running` returned
  **`running`** (`0` failed units). Rootfs usage: `3.1G` / `221G` (`207G` free).
- **Hardware keys (`#24`)**: `/dev/input/event0` (`pm8941_pwrkey`,
  `KEY_POWER`) and `/dev/input/event1` (`Volume keys`, `gpio-keys` on
  `pm8150_gpios` 6 & 7, `ACTIVE_LOW`, `KEY_VOLUMEUP`/`KEY_VOLUMEDOWN`,
  `power-source = <1>`, `pull-up 30uA`) registered cleanly with `evdev`.
  Physical button press testing pending.
- **`i2c13` & touch IC (`#24`)**:
  - `&gpi_dma1`, `&qupv3_id_1`, and `&i2c13` (`0xa94000`, `400 kHz`,
    `gpio36`/`gpio37` `func1`) probed cleanly with interconnects active and
    exposed `/dev/i2c-13` (runs in FIFO mode, `GENI_FW_REV=0x303`).
  - Note: blind `os.read(fd, 1)` scanning from `0x08` latched `gpio37` (SCL)
    low (`SE_GENI_IOS=0x05`, `Timeout cancel_m_cmd`); direct `I2C_RDWR` probing
    after clean boot kept both lines high cleanly.
  - Direct `I2C_RDWR` probe with `gpio38` (`ts_reset`) verified:
    - `gpio38=0`: `0x48` returned `ENXIO` (held in reset).
    - `gpio38=1` (`+50/300/800 ms`, `vreg_l1c_1p8` + `vreg_l13a_3p008` on):
      **`0x48` = Samsung `S6SY792`** (`DEVICE_ID(0x52) = 0xb0 0x37 0x92 0x01`,
      `BOOT_STATUS(0x55) = 0x10`, `0x59 = 0x00`; `0x21`/`0x23`/`0x60` = `0xff`).
    - `0x20` (`synaptics-s3706`) and `0x49` cleanly returned `ENXIO`.
  - **Remaining `#24` touch blocker**: `S6SY792` stays in bootloader mode
    (`0x55 = 0x10`) after hardware reset; mainline `s6sy761.c` requires
    `BS_APPLICATION` (`0x20`) and rejects `0x10` with `-ENODEV`, so no
    touchscreen DT node was added yet pending `s6sy792` firmware upload /
    driver bring-up.

### Final verified device state (`7.3.9-g760695821fe0`, `boot-final-760695821.img`)

- Live persistent Debian `trixie` (`cph2207`) on `/dev/sda11` over USB-C NCM
  key-only SSH (`172.16.42.1`), `mb014-net-watchdog.service` active.
- `systemctl is-system-running = running` (`0` failed units),
  `card1-DSI-1` `connected`/`enabled`/`1080x2400`, backlight `400/400`,
  `event0` (`pm8941_pwrkey`), `event1` (`Volume keys`), `/dev/i2c-13`, zero
  DRM/DSI/I2C errors, zero `devcoredump`s.

## 2026-12-20 (16:10–16:26 UTC) — `#24` S6SY792 touch, `#20`/`#24` Adreno 650 GPU, UI autostart

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`abl`/`ocdt`/`xbl`/`vbmeta`/`dtbo`/`boot`/GPT untouched, backups verified).
Branch `mb014-bringup`, commits `228f86e4a`, `28c15607b`, `d17083fb5`
(clean build `7.3.9-gd17083fb56db #13 SMP PREEMPT`, `make ARCH=arm64 LLVM=1 W=1
qcom/sm8250-oppo-cph2207.dtb` exited `0` with `0` warnings in
`sm8250-oppo-cph2207.dts`; 2 pre-existing warnings in `sm8250.dtsi` and
`pm8150b.dtsi`).

### `#24` — S6SY792 touch (`0x48` on `i2c13`) resolved without flashing

- Read-only flash readback (`0xD0`/`0xD1`/`0xD2` while holding `gpio38` high)
  proved all 3 firmware chunks already stored in the IC's internal flash match
  `odm` `tp/20135/FW_S6SY792_SAMSUNG_FAE.bin` (`206596` B, raw `TFIS`,
  SHA-256 `d155a8a5d37da78a68f409da9a968e3f4cb57e769597152a3c16e45a89cc3d97`)
  SHA-256 to SHA-256:
  - `chunk0` (`0x2000`, `0x2ed9c`): `c71ecbf6c92e376d4a583da618d918239182fe71d3d31c0d5f147e25656a0ad1`
  - `chunk1` (`0x34200`, `0x3600`): `e2df8b9908df6dd2510f69f15795468e40b17ff884a1fba6fa111a4fceb5a26e`
  - `chunk2` (`0x3fc00`, `0x2f8`): `3a866774ccb031fdc67bd8c29eba2a3ae158712ca9c5991608f9fc9ccf0ed647`
- Note: `FW_S6SY792_SAMSUNG.bin` (`206804` B) wraps the exact same `TFIS`
  payload after an `0x50`-byte `FwUp!` header with a `0x80`-byte footer.
- **Root cause of `BOOT_STATUS=0x10`**: TLMM left `gpio39` (`ts_int`) with its
  default internal `pull down` while unclaimed (`gpio39 : in low ... pull
  down`), keeping the S6SY792 in bootloader mode (`0x10`). No touch flash
  writes were performed.
- **Driver & DTS (`228f86e4a`, `28c15607b`, `d17083fb5`)**:
  - Extended `drivers/input/touchscreen/s6sy761.c` minimally with chip data
    for `samsung,s6sy792` (16-byte events, little-endian 16-bit coordinates,
    `left_events` at byte `8`, skip `s6sy761`-only register `0x30` write),
    optional active-low `reset-gpios`, and guarded `s6sy761_power_off()`.
  - Added `touchscreen@48` on `&i2c13` (`vdd-supply = <&vreg_l1c_1p8>` enabled
    before `avdd-supply = <&vreg_l13a_3p008>`, `reset-gpios = <&tlmm 38
    GPIO_ACTIVE_LOW>`, `interrupts = <39 IRQ_TYPE_LEVEL_LOW>`,
    `touchscreen-size-x = <1080>`, `touchscreen-size-y = <2400>`,
    `ts_int_default` + `ts_reset_default` `bias-disable`).
  - Dropped `regulator-always-on;` from `vreg_l1c_1p8` (`d17083fb5`).
- **Measured on `7.3.9-gd17083fb56db`**:
  - `s6sy761 13-0048: s6sy792 ready: devid=0x3792 panel=1080x2400 slots=10 fw=0x80`
  - `/dev/input/event2` (`s6sy792`): `ABS_MT_SLOT` `0..9`,
    `ABS_MT_POSITION_X` `0..1079`, `ABS_MT_POSITION_Y` `0..2399`,
    `ABS_MT_TOUCH_MAJOR`/`MINOR` `0..255`, `ABS_MT_PRESSURE` `0..255`.
  - `gpio38` = `out high func0 2mA no pull`, `gpio39` = `in high func0 2mA no pull`.
  - `pm8150a_l1` (`vreg_l1c_1p8`): `state=enabled uV=1800000 users=1`;
    `pm8150_l13` (`vreg_l13a_3p008`): `state=enabled uV=3008000 users=2`.
  - Zero I2C errors. Physical finger touch check still pending before closing `#24`.
- Verified copy of `FW_S6SY792_SAMSUNG_FAE.bin` staged at
  `/lib/firmware/s6sy792_20135.bin` on `/dev/sda11` only (no blobs in git).

### `#20` / `#24` — Adreno 650 GPU, `a650_zap`, and DSI PLL WARN

- **DT & memory reservation (`28c15607b`)**: enabled `&gmu` and `&gpu` with
  `zap-shader { firmware-name = "qcom/sm8250/oppo/cph2207/a650_zap.mdt"; };`
  using existing `gpu_mem@8e21a000` (`0x2000` B, `no-map;`), matching stock
  `dtb12` (`pil_gpu_region@8e21a000`, `qcom,chipid = <0x6050002>`, well clear
  of `ramoops@b0000000`). Kept `/delete-property/ interconnects;` on
  `&ufs_mem_hc`.
- **Firmware on `/dev/sda11` only (never committed to git)**:
  - Device-signed `a650_zap.{mdt,b00,b01,b02}` extracted read-only from
    `vendor` in `lun0-super.bin` -> `/lib/firmware/qcom/sm8250/oppo/cph2207/`
    (`mdt` `ac5e63db…53b5`, `b00` `ec9b9d5a…e0947`, `b01` `48091b54…6a4a`,
    `b02` `a415e545…113`).
  - `a650_gmu.bin` (`df79fa84…b01c`, `v2.1.8`) -> `/lib/firmware/qcom/`.
  - Stock vendor `a650_sqe.fw` was version `0x93`, rejected by Linux `7.3.9`
    (`Have version 93 need at least 95`); replaced on `/dev/sda11` with
    host `linux-firmware` `a650_sqe.fw` version `0x112` (SHA-256
    `c863ceac3a823af215205d7803776bfdc68098c2c2a5d2fd05b4aa77cd336b4b`).
- **Measured on `7.3.9-gd17083fb56db`**:
  - Expected early `-2` at `t=0.821 s` during `fb0` creation (prior to
    `/dev/sda11` mount at `t=1.288 s`); on first DRM open (`t=3.981 s`),
    `msm_dpu` loaded `qcom/a650_sqe.fw`, `qcom/a650_gmu.bin`, and
    `[drm] Loaded GMU firmware v2.1.8`.
  - `/dev/dri/renderD128` active; `gpu-initialized: 1`, `revision: 650
    (06050002)`, `rbbm-status: 0x00000000`, `last-fence: 1032 == retired-fence:
    1032`.
  - `keel` runs with `WLR_RENDERER=auto` using `/dev/dri/card1`,
    `/dev/dri/renderD128`, `dri_gbm.so`, `libEGL_mesa.so.0.0.0`,
    `libGLESv2.so.2.1.0`, and `/dmabuf:` fds (`33`, `37`). Mesa `25.0.7-2+deb13u1`.
  - **Zero** GPU faults, **zero** `devcoredump`s, and **empty**
    `/sys/fs/pstore` on `7.3.9-gd17083fb56db` (and on restart of
    `7.3.9-g28c15607b063`, which reached `last-fence: 2513`). Note: on the
    very first `a650_sqe.fw` `0x112` boot (`7.3.9-g28c15607b063`), one
    `hangcheck recover!` occurred at `t=19.983 s` (`fence 3d3`,
    `status=0x00800005` = `GPU_BUSY_IGN_AHB|CP_BUSY`, `rb 1f64/1f64`,
    `Atomic commit failed: Device or resource busy`), recovered cleanly, and
    did not recur.
  - `grim` captured crisp `1080x2400` lockscreen screenshots (`22K` on
    `7.3.9-gd17083fb56db`, `28K` on `7.3.9-g28c15607b063`).
- **DSI PLL(0) `t=0.51–0.54 s` WARN root cause (left untouched)**:
  `dsi_phy_driver_probe()` -> `devm_of_clk_add_hw_provider()` ->
  `clk_core_reparent_orphans()` -> `__clk_set_parent_after()` invokes
  `dsi_pll_7nm_vco_prepare()` on boot-enabled orphan `disp_cc_mdss_pclk0_clk`
  before `msm_dsi` configures dividers, failing lock (`status=0x00000000`) and
  triggering `clk_core_disable`/`clk_core_unprepare` WARN. Non-fatal; PLL locks
  cleanly once configured.

### `#24` / `#23` — UI autostart & watchdog

- Installed `/usr/local/sbin/omnipha-ui-start.sh` and enabled
  `omnipha-ui.service` (`After=seatd.service mb014-usb-net.service ssh.service`,
  `RuntimeDirectory=omnipha`, `RuntimeDirectoryMode=0700` so `pam_systemd`
  tmpfs on `/run/user/0` cannot mask `wayland-0` on SSH login,
  `StartLimitIntervalSec=60`/`StartLimitBurst=3` in `[Unit]`, selects
  `msm_dpu`/`msm` card and `WLR_RENDERER=auto` when `/dev/dri/renderD128`
  exists else `pixman`).
- Final RSS on `7.3.9-gd17083fb56db`: `keel` `166568 KB`, `deck` `145512 KB`,
  `rudder` `48604 KB`, `seatd` `1788 KB`.
- Verified `mb014-net-watchdog.service` uses a monotonic `sleep 5` / `elapsed`
  loop up to `LIMIT=600` (immune to the `1970 -> 2026` RTC jump; systemd's
  `"56 years 11 months"` display was purely wall-clock delta) and exited
  `0/SUCCESS` after `5 s`.

### Final verified device state (`7.3.9-gd17083fb56db`, `boot-final-gpu-touch-d17083fb5.img`)

- Boot image SHA-256:
  `da4bc587d6b2fba11495fc6dc4c2d271131cc109c169155dcfe2938e0abd3159`
  (`/home/gregor/mb014-work/debian-head-boot/final-gpu-touch-d17083fb5/`,
  rollback `debian-persistent-boot/` untouched).
- Live persistent Debian `trixie` (`cph2207`) on `/dev/sda11` over USB-C NCM
  key-only SSH (`172.16.42.1`), `systemctl is-system-running = running`,
  `mb014-net-watchdog.service` (`0/SUCCESS`), `omnipha-ui.service` (`active
  (running)`, Freedreno GLES2 + `dmabuf`), `card1-DSI-1`
  `connected`/`enabled`/`On`, backlight `400/400`, `event0` (`pm8941_pwrkey`),
  `event1` (`Volume keys`), `event2` (`s6sy792`), zero DRM/DSI/I2C/GPU errors,
  zero `devcoredump`s, empty `/sys/fs/pstore`.
- Pending physical checks: panel visual check (`#20`), finger touch (`#24`),
  and physical button presses (`#24`).

## 2026-12-20 (16:38–16:48 UTC) — `#24` UI session D-Bus/`rudder`/touch axis, `#20` GPU rails, `#23` QCA6390 Wi-Fi

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`abl`/`ocdt`/`xbl`/`vbmeta`/`dtbo`/`boot`/GPT untouched, backups verified).
Branch `mb014-bringup`, commits `197c19905`, `3314d262a`, `8ff23829d`
(clean build `7.3.9-g8ff23829dc69 #15 SMP PREEMPT`, `make ARCH=arm64 LLVM=1 W=1
qcom/sm8250-oppo-cph2207.dtb` exited `0` with `0` warnings in
`sm8250-oppo-cph2207.dts`; 2 pre-existing warnings in `sm8250.dtsi` and
`pm8150b.dtsi`).

### `#24` — UI session D-Bus, `rudder` OSK, and `s6sy792` axis fix

- **Session D-Bus (`/usr/local/sbin/omnipha-ui-start.sh`)**: wrapped `keel` in
  `/usr/bin/dbus-run-session -- /usr/bin/keel ...` and exported
  `XDG_SESSION_TYPE=wayland`, `XDG_CURRENT_DESKTOP=Phosh:GNOME`, and
  `NO_AT_BRIDGE=1`.
  - Eliminated `rudder-osk-dbus-CRITICAL`, `keel` screensaver proxy warning
    (`org.gnome.ScreenSaver` owned by `deck`), `dbind-WARNING` (AT-SPI), and
    `deck`'s session-bus warnings (`phosh-osk-manager-CRITICAL`, `mpris`,
    `presence`, `monitor`, `launcher-entry`, `app-tracker`, `bt`,
    `emergency-calls`, `feedback`). Remaining non-critical notes:
    `org.gnome.SessionManager` not installed, PolKit `No session for pid`, and
    missing `blobs-d.svg` wallpaper.
  - `rudder` registers `sm.puri.OSK0` (`/sm/puri/OSK0`); calling
    `sm.puri.OSK0.SetVisible true` flipped `Visible` `false -> true`.
  - With `deck --unlocked` and `KEY_ESC` via `/dev/uinput` to close the
    fullscreen `Show All Apps` drawer, `grim` captured `deck` (top panel +
    home bar) and `rudder` (QWERTY OSK) rendered together on Adreno 650 GLES2
    (`47K`, `1080x2400`). Restored default locked boot config afterward
    (`rudder.log`: zero warnings/errors; `keel`: zero warnings/errors).
- **`s6sy792` axis warning (`197c19905`)**: `drivers/input/touchscreen/s6sy761.c`
  only registers `ABS_MT_POSITION_{X,Y}` (never `ABS_X`/`ABS_Y`), so checking
  `ABS_X`/`ABS_Y` always printed `the axis have not been set`. Fixed to check
  `ABS_MT_POSITION_X`/`ABS_MT_POSITION_Y`; warning gone on `7.3.9-g3314d262ad29`
  and `7.3.9-g8ff23829dc69`.
- **udev / compositor binding**: `/dev/input/event2` reports `ID_INPUT=1`,
  `ID_INPUT_TOUCHSCREEN=1`, `ID_PATH=platform-a94000.i2c` (`s6sy792`,
  `1080x2400`). Verified `keel` holds open `/dev/input/event0`,
  `/dev/input/event1`, and `/dev/input/event2` (`libinput` CLI package not
  installed).

### `#20` / `#24` — Adreno 650 dummy regulator check & clean-boot stability

- `drivers/gpu/drm/msm/msm_gpu.c:959-967` calls non-optional
  `devm_regulator_get()` for `"vdd"` and `"vddcx"` (used by older A3xx–A5xx
  targets). Zero `sm8250*.dts*` boards declare `vdd-supply`/`vddcx-supply` on
  `&gpu`; on SM8250 (`A650`), GMU manages CX/GX rails through RPMh
  (`GPU_CX_GDSC`/`GPU_GX_GDSC`). Left untouched.
- Zero `hangcheck` events, zero GPU faults, zero `devcoredump`s, and empty
  `/sys/fs/pstore` across two clean boots (`7.3.9-g3314d262ad29` `last-fence:
  1031`, `7.3.9-g8ff23829dc69` `last-fence: 1623 == retired-fence: 1623`,
  `rbbm-status: 0x00000000`).

### `#23` — QCA6390 Wi-Fi (`ath11k_pci`, PCIe0)

- **DT (`3314d262a`, `8ff23829d`)**:
  - Enabled `&pcie0`, `&pcie0_phy` (`vreg_l5a_0p88`, `vreg_l9a_1p2`),
    `&pcieport0` `wifi@0` (`pci17cb,1101`), `qca6390_pmu` (`wlan-enable-gpios`
    GPIO 20, `bt-enable-gpios` GPIO 21, `bt_en_*`/`wlan_en_*` pinctrl, none
    TZ-protected), and stock DTB 12 SMPS rails (`vreg_s5a_1p9`,
    `vreg_s6a_0p95`, `vreg_s8c_1p3`).
  - First boot (`7.3.9-g3314d262ad29`) hit `smps2: could not find RPMh address
    for resource smpf2` because `CPH2207` has no `pm8009` (`/sys/bus/spmi`
    only exposes `0-00..0-05`), matching stock DTB 12, DTBO 26 `frag@65`, and
    upstream `sm8250-lenovo-q706f.dts`. Commit `8ff23829d` dropped
    `regulators-2` and pointed `vddpmu`/`vddrfa0p95` to `vreg_s6a_0p95`.
- **Firmware on `/dev/sda11` only (never committed to git)**:
  - Host `linux-firmware` `ath11k/QCA6390/hw2.0/`:
    `amss.bin` (`8ab2a064…72ff`), `board-2.bin` (`4aa9f0fe…c091`),
    `m3.bin` (`1921d25e…3fad6`).
  - Also copied host `regulatory.db{,.p7s}` to `/lib/firmware/` (loaded on next
    boot).
- **Measured on `7.3.9-g8ff23829dc69`**:
  - `qca6390 hw2.0` enumerated at PCI `0000:01:00.0`, MHI reached `MISSION
    MODE`, `chip_id 0x0 chip_family 0xb board_id 0xff`, `fw_version 0x10121492`,
    renamed `wlan0` -> `wlp1s0`, `rfkill0` `soft=0 hard=0`.
  - Direct `nl80211` scan (`ip link set wlp1s0 up`; `nmcli` reports
    `unavailable` because `wpasupplicant` is not installed, and `iw` is not
    installed): **66 BSSs** discovered (**44** × `2.4 GHz`, **22** × `5 GHz`;
    strongest `2462 MHz` `-63.0 dBm`, `5520 MHz` `-71.0 dBm`; SSIDs/BSSIDs
    omitted).

### Final verified device state (`7.3.9-g8ff23829dc69`, `boot-wifi-s6a-8ff23829d.img`)

- Boot image SHA-256:
  `5a7d87f7e02b1b8a01d964891b734be732ae30950d55e5fda6397663b37463c1`
  (`/home/gregor/mb014-work/debian-head-boot/wifi-s6a-8ff23829d/`, rollback
  `debian-persistent-boot/` untouched).
- Live persistent Debian `trixie` (`cph2207`) on `/dev/sda11` over USB-C NCM
  key-only SSH (`172.16.42.1`), `systemctl is-system-running = running`,
  `mb014-net-watchdog.service` (`0/SUCCESS`), `omnipha-ui.service` (`active
  (running)`, session D-Bus, Adreno 650 GLES2 + `dmabuf`, zero
  `rudder`/`keel` errors), `card1-DSI-1` `connected`/`enabled`, backlight
  `400/400`, `event0`/`event1`/`event2` (`s6sy792`, zero axis warning),
  `wlp1s0` (`ath11k_pci`, `66` BSS scan), zero DRM/DSI/I2C/GPU errors, zero
  `devcoredump`s, empty `/sys/fs/pstore`.
- Pending physical checks: panel visual check (`#20`), finger touch (`#24`),
  and physical button presses (`#24`).

## 2026-12-20 (17:06–17:15 UTC) — `#23` NetworkManager Wi-Fi readiness & `#24` touch usability/audit

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only;
`abl`/`ocdt`/`xbl`/`vbmeta`/`dtbo`/`boot`/GPT untouched, backups verified).
Kernel: `7.3.9-g8ff23829dc69 #15 SMP PREEMPT Sun Dec 20 17:43:39 CET 2026`
(branch `mb014-bringup`, base commit `e0e831618`, kernel commit `8ff23829d`,
boot image `boot-wifi-s6a-8ff23829d.img` SHA-256
`5a7d87f7e02b1b8a01d964891b734be732ae30950d55e5fda6397663b37463c1`).
No SSIDs, BSSIDs, or credentials are recorded below or saved on-device.

### `#23` — `wpa_supplicant` + NetworkManager Wi-Fi stack & open-AP test

- **Packages installed** (over NCM NAT route; `network-manager 1.52.1-1` was
  already installed): `wpasupplicant` (`2:2.10-24+deb13u2`), `iw`
  (`6.9-1+b1`), `iperf3` (`3.18-2+deb13u2`), `rfkill` (`2.41.5-0+deb13u1`),
  and `libinput-tools` (`1.28.1-1+deb13u1`). Rootfs usage: `3.2G` / `221G`
  (`207G` free).
- **NetworkManager wiring**: `nmcli device set wlp1s0 managed yes` brought
  `wlp1s0` under NM (`disconnected`; `p2p-dev-wlp1s0` present; `usb0` stays
  `unmanaged` via `/etc/NetworkManager/conf.d/10-mb014-unmanaged.conf`). Both
  `NetworkManager` and `wpa_supplicant` services are `active`. `rfkill0`
  reports `Soft blocked: no`, `Hard blocked: no`; `iw reg get` reports global
  `00`, `phy#0` (self-managed) `US: DFS-FCC`.
- **Profile template (on-device only, no credentials)**:
  `/etc/NetworkManager/wifi-wpa2-psk.nmconnection.template` (`0600`,
  `autoconnect=false`, `route-metric=600`, placeholder `ssid`/`psk`).
- **NM scan (`wlp1s0`)**: **68 BSSs** (**44** × `2.4 GHz`, **24** × `5 GHz`,
  **0** × `6 GHz`; max NM signal `64` on `2.4 GHz`, `45` on `5 GHz`; security
  counts: `52` WPA2, `7` WPA2/WPA3, `7` open [`6` public/guest-keyword + `1`
  hidden], `1` WPA1/WPA2, `1` WPA1/WPA2 802.1X; SSIDs/BSSIDs omitted).
- **Open public ISP hotspot association/DHCP test** (temporary NM profile with
  `autoconnect=no`, `route-metric=600`, deleted immediately afterward; `usb0`
  remained default route throughout):
  - Candidate 0 (`2462 MHz`, `-69 dBm`, `HE-MCS 4 HE-NSS 2`, RX `103.2 Mbit/s`,
    TX `6.0 Mbit/s`): association + DHCP **`5.51 s`** (`rc=0`, IPv4 + GW
    obtained); GW ping `10/10` (`0%` loss,
    `min/avg/max/mdev = 19.944/40.577/67.137/13.248 ms`); `1.1.1.1` ping
    `0/5` (`100%` loss); HTTP probe `302` (`0.189 s`, captive-portal walled
    garden).
  - Candidate 1 (`2462 MHz`, `-69 dBm`, `HE-MCS 6 HE-NSS 2`, RX `154.8 Mbit/s`,
    TX `6.0 Mbit/s`): association + DHCP **`6.21 s`** (`rc=0`, IPv4 + GW
    obtained); GW ping `9/10` (`10%` loss,
    `21.732/336.212/1062.909/387.592 ms`); `1.1.1.1` ping `0/5` (`100%` loss);
    HTTP probe `302` (`0.171 s`, captive portal).
  - Authenticated internet L3 throughput over Wi-Fi remains unmeasured
    because visible open hotspots are captive-portal walled gardens and WPA2/3
    passwords were not guessed.
- **NCM baseline comparison (`usb0`, `172.16.42.1` <-> `172.16.42.2`)**:
  - Ping to host `172.16.42.2`: `10/10` (`0%` loss,
    `2.390/2.577/2.816/0.140 ms`).
  - Ping to `1.1.1.1` (host Wi-Fi NAT): `10/10` (`0%` loss,
    `18.189/46.670/107.462/32.656 ms`).
  - Raw TCP (5 s Python socket, direct host<->device; `iperf3` absent on
    host): host->device **`338.41 Mbps`** (device RX `336.66 Mbps`),
    device->host **`365.46 Mbps`** (device TX `368.62 Mbps`).
  - HTTP `10 MB` download (via host Wi-Fi NAT): `HTTP 200`, `4.601 s`,
    `2,173,231 B/s` (`17.39 Mbps`).

### `#24` — Touch usability measurements, `s6sy792` register/driver audit & GPU check

- **Physical `/dev/input/event2` (`s6sy792`) vs virtual `uinput`**:
  `uinput` creates a separate virtual device (`/dev/input/event3`), not events
  on `/dev/input/event2`; without physical finger contact on the glass, real
  `s6sy792` event Hz and touch-down latency were **not** measured in this
  automated run.
- **`libinput` & `keel` config check**:
  - `libinput list-devices` (`/dev/input/event2`): `Capabilities: touch`,
    `Calibration: identity matrix`, `Accel profiles: n/a` (no pointer accel on
    touchscreens), `libinput quirks list /dev/input/event2`: empty (no pressure
    threshold quirk). `evtest` shows `ABS_MT_SLOT 0..9`, `ABS_MT_POSITION_X
    0..1079`, `ABS_MT_POSITION_Y 0..2399`, `ABS_MT_TOUCH_MAJOR/MINOR 0..255`,
    `ABS_MT_PRESSURE 0..255`, `INPUT_PROP_DIRECT` (plus mirrored `ABS_X`/`ABS_Y`/
    `ABS_PRESSURE`/`BTN_TOUCH`).
  - `keel/src/pointer.c` applies libinput accel/scroll/tap settings only to
    pointers/touchpads, not `WLR_INPUT_DEVICE_TOUCH` (`keel/src/touch.c` sets
    no accel or pressure threshold).
  - `/etc/deck/keel.ini` sets `DSI-1` `mode = 1080x2400` (without `@90`), so
    the panel runs at **`60 Hz`** (`disp_cc_mdss_pclk0_clk = 58031775 Hz`;
    `90 Hz` at `87047662 Hz` unused).
- **Physical `s6sy792` interrupt/I2C & register audit (read-only)**:
  - `gpio39`: `in high func0 2mA no pull`; IRQ `169` (`s6sy761_irq`,
    `msmgpio 39 Level`, `level`, matching stock DTBO 26 `0x2008` =
    `IRQF_ONESHOT | IRQF_TRIGGER_LOW`). `3 s` idle check produced `0` new IRQs.
  - Cumulative counts from the owner's prior touch session: `s6sy761_irq` =
    `1830`, `a94000.i2c` = `5527` (`3.02` I2C IRQs/touch IRQ — consistent with
    ~1 event per IRQ, no interrupt storm). At `400 kHz` I2C
    (`gcc_qupv3_wrap1_s5_clk = 19.2 MHz`), a 16-byte `0x60` read takes
    `~0.43 ms` (`~2.3 kHz` bus ceiling).
  - Read-only `I2C_RDWR` register dump cross-checked against vendor reference
    `sec_drivers_s6sy792.{c,h}`: `0x21=0x80`, `0x22="SE7\x92"`,
    `0x23=04 38 09 60 04 38 09 60 10 24 00` (`1080x2400`, `tx=16`, `rx=36`),
    `0x30=61 00` (touch + palm), `0x32=01` (non-charger), `0x33=10` (normal),
    `0x3f=00 00 00 14`, `0x40=00 ff`, `0x45=00 ff`, `0x52=ac 37 92`,
    `0x55=0x20` (app mode), `0x89=00` (IRQ enabled), `0x90=ff`, `0x91=ff`,
    `0x93=32 ff ff ff`, `0xa3=28 22 01 00`, `0xa4=bd 55 01 05`,
    `0xa5=bd 55 01 21`, `0xaf=00 02 01 00 ff` (TOUCH mode), `0xbc=ff`,
    `0xe4=00` (APP_NORMAL).
  - `s6sy761.c` `s6sy792_chip` matches `struct sec_event_coordinate` on bytes
    `0..8` (`event[0]` eid/tid/tchsta, LE16 `x`/`y`, `major`, `z & 0x3f`,
    `left_event = event[8] & 0x3f`). No kernel driver change was committed
    without reproducing `<30 Hz` on physical `event2`.
  - Noted latent items to check after physical `event2` trace: (1) on
    overflow (`n_events > 31`), `s6sy761_irq_handler()` returns without
    sending `0x62` (`CLEAR_EVENT_STACK`), risking a stuck level-low IRQ;
    (2) `s6sy761_report_coordinates()` calls `input_sync()` per event and
    omits `input_mt_sync_frame()`; (3) stock DTBO 26 sets
    `touchpanel,panel-coords = <5400 12000>` (`5×`), whereas `0x23` reports
    `1080x2400` directly.
- **Virtual `uinput` -> `libinput record` benchmark (`/dev/input/event3`, `1080x2400`)**:
  - Target `60 Hz`: `62` frames, `1.001 s`, **`59.97 Hz`**, down->first motion
    `17.949 ms`, delta min/avg/max `15.490 / 16.674 / 17.949 ms`.
  - Target `120 Hz`: `122` frames, `1.000 s`, **`119.97 Hz`**, down->first
    motion `8.502 ms`, delta min/avg/max `7.905 / 8.335 / 8.844 ms`.
  - Target `240 Hz`: `122` frames, `0.500 s`, **`239.91 Hz`**, down->first
    motion `4.372 ms`, delta min/avg/max `3.947 / 4.168 / 4.391 ms`.
  - (Healthy touchscreen reference: ~60–120 Hz, `8.3–16.7 ms` period; userspace
    `evdev -> libinput` shows zero throttling up to 240 Hz.)
- **Compositor / GPU lockscreen vertical drag (`120 Hz` target input)**:
  - Active-only window (`2.189 s`): `FENCE_DELTA = 89` (**`40.65` GPU
    frames/s** on `60 Hz` panel), `DSI_ISR = 39.74 Hz`, `MSM = 159.88 Hz`,
    `GPU_IRQ = 40.65 Hz`.
  - Full `2.501 s` run (incl. `0.5 s` release tail): `FENCE_DELTA = 92`
    (`36.8/s`), `keel` CPU **`7.2%`**, `deck` CPU **`5.6%`**, GPU
    `305 MHz` (`simple_ondemand`, max `587 MHz`), `rbbm-status: 0x00000000`,
    `last-fence == retired-fence`, zero faults during drag.
  - One earlier Adreno 650 hangcheck recovery occurred during boot 1 at
    `t=151.309 s` (`16:48:05`, after `omnipha-ui.service` restart): `gpu fault
    ring 0 fence 65a status 00800005`, `offending task: keel:gdrv0`,
    `[render/gles2/pass.c:315] GPU reset (guilty)`, `Re-creating renderer`.

### `#18` guard & clean reboot persistence check

- **Important clarification on Debian `#18` guard**: `mb014-net-watchdog.service`
  is a **boot-time connectivity watchdog**, not an idle timeout. It arms at
  boot (`2.836 s` post-reboot; `2.376 s` prior boot) to return to bootloader
  via `/usr/local/bin/reboot-mode bootloader` if USB gadget / `172.16.42.1/24`
  / SSH port 22 stay down for `600 s`, and **disarms after `5 s` once healthy**
  (exited `0/SUCCESS`). Prior boot stayed up **`26 min`** idle without
  rebooting. Initramfs (`init-persistent-debian.sh`) keeps the `600 s`
  fastboot-return timer plus `/dev/watchdog` (`-t 5 -T 30`) for the initramfs
  stage.
- **Clean reboot cycle verified**: `/usr/local/bin/reboot-mode bootloader` ->
  Fastboot (`18d1:d00d`) -> `fastboot reboot bootloader` (re-enumerated `6 s`)
  -> `fastboot boot boot-wifi-s6a-8ff23829d.img` (`OKAY 2.942 s`) -> NCM
  `18d1:d001` at `5 s`.
- **Post-reboot state**: `systemctl is-system-running = running` (`0` failed
  units), `mb014-net-watchdog.service` disarmed at `5 s` (`0/SUCCESS`),
  `NetworkManager`/`wpa_supplicant`/`omnipha-ui.service`/`seatd`/`ssh` all
  `active`, `wlp1s0` managed (`disconnected`, `nmcli connection show` = `lo`
  only), `/etc/NetworkManager/wifi-wpa2-psk.nmconnection.template` (`0600`)
  and `libinput`/`iw`/`iperf3`/`wpa_supplicant`/`rfkill` persisted, `s6sy792`
  ready (`devid=0x3792 panel=1080x2400 slots=10 fw=0x80`, zero axis warning),
  `ath11k_pci` `MISSION MODE`, GPU `rbbm-status: 0x00000000` (`last-fence:
  279 == retired-fence: 279`, zero GPU faults), empty `/sys/fs/pstore`.
- **Pending owner checks**: (1) physical finger `libinput record` capture on
  `/dev/input/event2` (to measure real `s6sy792` Hz, touch-down latency, and
  coordinate range `1080x2400` vs `5400x12000`); (2) optional authenticated
  Wi-Fi AP/hotspot throughput test (runtime credentials only, never
  committed); (3) physical button presses (`#24`).

## 2026-12-20 (17:43–17:56 UTC) — `#24` real touch root cause (`5400x12000`), `s6sy761` fixes, and `#20` 90 Hz panel test

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`timeout 60`, `reboot bootloader` between boots; `abl`/`ocdt`/`xbl`/`vbmeta`/
`dtbo`/`boot`/GPT untouched, backups verified).
Baseline kernel: `7.3.9-g8ff23829dc69 #15 SMP PREEMPT`.
Fixed kernel: `7.3.9-g7183cc44c0d2 #17 SMP PREEMPT Sun Dec 20 18:47:06 CET 2026`
(branch `mb014-bringup`, commits `14233a665` and `7183cc44c`,
`boot-touch-7183cc44c.img` SHA-256
`e917cb7b024268278988ab261b80a007318963c83268791217ad04f52337c004`).
No SSIDs, BSSIDs, or credentials are recorded or committed.

### `#20` — 90 Hz panel test (`1080x2400@90Hz`)

- `drivers/gpu/drm/panel/panel-samsung-amb655x.c` already includes both DTBO 26
  `AMB655XL08` modes (`1080x2400 @ 90 Hz` and `60 Hz`, matching `0x60`
  `0x10`/`0x00` and `24`/`34 ms` post-on delays). Because
  `drm_connector_helper_get_modes_fixed()` sets `DRM_MODE_TYPE_PREFERRED`
  unconditionally, both modes are flagged `preferred` in `modetest -M msm`.
- `keel` (`src/settings.c:231`) asserts the `Hz` suffix: `mode = 1080x2400@90`
  aborted with status `134` (`strcmp ("Hz", end) == 0`); setting
  `mode = 1080x2400@90Hz` in `/etc/deck/keel.ini` (60 Hz backup saved at
  `/root/keel.ini.60hz.bak`) switched cleanly to `pclk0=87047852`,
  `byte0=65285888` (`1.500×` of 60 Hz `58031775` / `43523831`).
- `grim` captured a crisp `1080x2400` lockscreen (`29K`, visually verified).
- **10-minute stability test (`7.3.9-g8ff23829dc69`, `601.6 s`, 11 samples @ 60 s)**:
  `ui=active`, `dsi=enabled`, `pclk0=87047852`, `byte0=65285888`, `bl=400`,
  `rbbm-status=0x00000000`, `last-fence==retired-fence` (`3000 -> 3024`),
  **`0` new DRM/DSI/DPU/GPU errors** (incl. real touch activity
  `s6sy761_irq` `729 -> 3535`).
- Active `180 Hz` `uinput` vertical drag (`2.000 s` on `7.3.9-g7183cc44c0d2`):
  `dsi_isr` `130` (**`64.99 Hz`** vs `39.74 Hz` on 60 Hz), `msm` `459`
  (`229.48 Hz`), `fence_delta` `260` (`129.99/s`).
- Currently left live at `1080x2400@90Hz` and offered to the owner as default
  (pending owner confirmation; `#18` guard `mb014-net-watchdog.service` stays
  enabled and disarmed at `7.45 s`, `Result=success`, `ExecMainStatus=0`).
- Note: one benign Adreno 650 `hangcheck recover!` (`fence 506`,
  `status 00800005`, `keel`) occurred at `t=17.1 s` after booting
  `7.3.9-g7183cc44c0d2` (same startup pattern seen on 60 Hz); GPU recovered
  cleanly (`rbbm-status: 0x00000000`, `last-fence==retired-fence==2416`).

### `#24` — `s6sy792` register audit, commits `14233a665` / `7183cc44c`, and real `libinput record`

- **Vendor register check** (cross-checked against `sec_drivers_s6sy792.{c,h}`,
  OPPO SM8250 `s6sy791`, and OnePlus SM8350 `s6sy792`):
  - `s6sy761.c` is purely IRQ-driven (no polling timer).
  - `0xAF` (`SEC_READ_TS_STATUS`, 5 B): read-only status (`00 02 01 00 ff`).
  - `0xE4` (`SEC_CMD_SET_POWER_MODE` / `APP_MODE`): already `0x00` (normal).
  - `0x40` (`SEC_CMD_REFRESH_RATE_SWITCH`, `00 ff`): live read-write-readback
    probe accepted `0x3c`/`0x5a`/`0x78`/`0xf0`/`0x01`/`0x00` (`boot_status=0x20`,
    restored to `0x00`; `ts_status` byte 3 transiently showed `0x04` before
    returning to `0x00`).
  - `0x45` (`SEC_CMD_GAME_MODE`, `00 ff`; `dtbo26` sets `game_switch_support`):
    accepted `0x01`/`0x02`/`0x78`/`0xf0`/`0x00` (`boot_status=0x20`, restored
    to `0x00`).
- **Commits**:
  - `14233a665`: `drivers/input/touchscreen/s6sy761.c` — send
    `S6SY761_CLEAR_EVENT_STACK` (`0x62`) on overflow (`left_events > 31`),
    remove per-event `input_sync()`, guard `tid < tx_channel`, `break` instead
    of `return` on empty slot, call `input_mt_sync_frame()` + `input_sync()`
    once per IRQ frame when coordinates were reported, and add default-off
    module params `s6sy792_report_rate` (`0x40`, `0`/`60`/`90`/`120`/`240`) and
    `s6sy792_game_mode` (`0x45`, `0..254`). `checkpatch.pl`: `0` errors, `0`
    warnings.
  - `7183cc44c`: `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` — set
    `touchscreen-size-x = <5400>; touchscreen-size-y = <12000>;` matching stock
    DTBO 26 `touchpanel,panel-coords = <5400 12000>` and real hardware reports.
    `make W=1 qcom/sm8250-oppo-cph2207.dtb`: `0` warnings in board DTS (`2`
    pre-existing in `sm8250.dtsi` and `pm8150b.dtsi`).
  - Matching `/lib/modules/7.3.9-g7183cc44c0d2` (`17M`, `root:root` `0755`/`0644`)
    staged on `/dev/sda11` alongside prior module trees.
  - Runtime defaults verified: `s6sy792_report_rate=0`, `s6sy792_game_mode=0`
    (non-zero register override effect above native `~180 Hz` not yet tested
    with owner).
- **Real-device `libinput record /dev/input/event2` (before vs after)**:

| Metric | Before (`7.3.9-g8ff23829dc69`) | After (`7.3.9-g7183cc44c0d2`) |
|---|---|---|
| Capture file / frames | `touch-90hz.yml` / `1633` (`507 KB`) | `touch-7183cc44c.yml` / `398` (`224 KB`) |
| `ABS_X` / `ABS_MT_POSITION_X` max | `1079` | **`5399`** |
| `ABS_Y` / `ABS_MT_POSITION_Y` max | `2399` | **`11999`** |
| Observed X min/max (`oob`) | `338 / 5399` (`1369/1424 = 96.1%`) | `143 / 5399` (**`0/331 = 0.0%`**) |
| Observed Y min/max (`oob`) | `0 / 11999` (`1225/1438 = 85.2%`) | `97 / 11566` (**`0/357 = 0.0%`**) |
| Sub-1 ms split frames | `36` (`0.014–0.043 ms`) | **`0`** |
| `multi_slot_frames` (slots used) | `0` (`[0, 1]`) | **`52`** (`[0, 1, 2, 3, 4]`) |
| `BTN_TOUCH`/`ABS_X`/`ABS_Y`/`ABS_PRESSURE` | `0 / 0 / 0 / 0` | **`10 / 258 / 274 / 183`** |
| Continuous dt (`<=50 ms`) min/med/avg/max | `0.013 / 5.481 / 5.579 / 29.247 ms` | `3.066 / 5.538 / 6.828 / 49.538 ms` |
| Continuous median rate | `182.47 Hz` (`1463/1632` in `4–7 ms`) | `180.59 Hz` (`341/397` in `4–7 ms`) |
| Pressure min/med/avg/max (`zeros`) | `14 / 33.0 / 32.3 / 54` (`0/829`) | `10 / 39.0 / 38.1 / 62` (`0/323`) |
| Major min/med/max | `6 / 9.0 / 13` | `5 / 10.0 / 17` |
| Down->first-move min/med/avg/max | `24.6 / 37.4 / 39.2 / 64.9 ms` (`n=33`) | `32.7 / 78.6 / 154.2 / 429.5 ms` (`n=10`) |
| Press / release balance | `34 / 33` | `13 / 13` |
| `s6sy761_irq` / `a94000.i2c` delta | `+1670` / `+5118` | `+504` / `+2472` |
| `dsi_isr` / `msm` delta during capture | `+5` / `+26` | **`+174` / `+596`** |

- **Root cause confirmed**: S6SY792 already reports at `~180 Hz` natively, but
  its 5× sub-pixel coordinate range (`0..5399` × `0..11999`) exceeded the old
  `1080x2400` DTS/register `0x23` bounds (`96.1%` X and `85.2%` Y out of
  bounds), causing `libinput` to clamp almost the whole screen and leaving the
  UI nearly unresponsive (`dsi_isr +5` -> `+174` after fix). After fix, owner
  successfully triggered `deck`'s lockscreen unlock prompt (`pam_unix(phosh:auth):
  authentication failure ... user=root`, expected because `root` password is
  locked).
- Zero `s6sy` overflow, I2C, DSI, or new GPU errors during post-fix capture.

### Remaining open items

- Owner confirmation on keeping `1080x2400@90Hz` as default in
  `/etc/deck/keel.ini` (60 Hz backup at `/root/keel.ini.60hz.bak`).
- Optional owner test of `s6sy792_report_rate` (`0x40`) / `s6sy792_game_mode`
  (`0x45`) non-zero values if rate above native `~180 Hz` is desired.
- `#23` Wi-Fi authenticated `iperf3` LAN throughput test (requested in
  Telegram message `5344`; runtime credentials only, never committed; `iperf3`
  is installed on-device, absent on host).
- `#24` physical button press test and setting a non-locked user/password for
  `deck` lockscreen unlock (not done here).

## 2026-12-20 (18:00–18:04 UTC) — `#24` full stack-drain, `always_clear_stack` (`0x62`), and sysfs `stats`

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`timeout 60`, `reboot bootloader` between boots; `abl`/`ocdt`/`xbl`/`vbmeta`/
`dtbo`/`boot`/GPT untouched, backups verified).
Kernel: `7.3.9-g2ba045403740 #18 SMP PREEMPT Sun Dec 20 19:00:07 CET 2026`
(branch `mb014-bringup`, commit `2ba045403`,
`boot-touch-drain-2ba045403.img` SHA-256
`00edaf3673c4c2d7f617e638dfdb46941c724d1c9bd9fb99c8c565b17f806875`).
Note: the earlier 30-min `tmpfs` recording PID `3373` (`/tmp/touch-long.yaml`,
started `18:46 CET`) was lost when the device rebooted into
`7.3.9-g7183cc44c0d2` at `18:54:02 CET` before the `18:46 CET` correction
message arrived (`18:57:23 CET`). All new captures are stored persistently
under `/root/` (ext4).

### Vendor handshake comparison & commit `2ba045403`

- Cross-checked against local vendor
  `android_kernel_modules_and_devicetree_oneplus_sm8350/vendor/oplus/kernel/touchpanel/oplus_touchscreen/Samsung/S6SY792/sec_drivers_s6sy792.{c,h}`:
  - Reads `0x60` (16 B), checks `left_event_cnt = first_event[8] & 0x3F`, sends
    `CLEAR_EVENT_STACK` (`0x62`, 0 data B) on overflow (`> 31`), drains `0x61`
    (`READ_ALL_EVENT`; vendor caps at `max_num - 1 = 9`, mainline drains up to
    `31`), releases all slots on `SEC_ERR_EVENT_QUEUE_FULL` (`stype=1, id=1`),
    and resends `SENSE_ON` (`0x10`) on watchdog reset (`INFO 0x20`). Vendor does
    not send `0x62` after normal drains.
- Commit `2ba045403` (`drivers/input/touchscreen/s6sy761.c`, `checkpatch.pl`:
  `0` errors, `0` warnings):
  - Drains up to `31` queued events via `0x61` and flushes a frame
    (`input_mt_sync_frame()` + `input_sync()`) whenever a finger slot repeats
    inside a batch so intermediate motion is preserved while multi-finger
    updates remain atomic.
  - Handles `SEC_ERR_EVENT_QUEUE_FULL` (releases all slots) and watchdog reset
    `INFO 0x20` (resends `SENSE_ON 0x10`).
  - Adds runtime-toggleable `s6sy792_always_clear_stack` (default `true`,
    `0644`): writes `0x62` after draining every S6SY792 IRQ stack (allows A/B
    comparison with overflow-only clearing).
  - Adds read-only `/sys/bus/i2c/devices/13-0048/stats` accounting every IRQ.
- Live `0x62` command sanity test (`I2C_RDWR` prior to reboot) kept
  `boot_status=0x20`, `ts_status=00 02 01 00 ff`, and cleared `ev0` to zeros.

### Measured sustained swipe capture (`/root/touch-2ba045403.yaml`, `241185` B)

- Runtime params: `s6sy792_always_clear_stack=Y`, `s6sy792_report_rate=0`,
  `s6sy792_game_mode=0`. Panel at `1080x2400@90Hz` (`pclk0=87047852`,
  `byte0=65285888`, `bl=400/4095`). `#18` guard disarmed (`Result=success`,
  `ExecMainStatus=0`).
- **Sysfs `stats` & IRQ delta (100% accounted for)**:
  - Before: `irq=66 empty=0 overflow=0 queue_full=0 wdg_reset=0 status=9 coord=57 frames=57 read_all=0 read_err=0 clear_ok=66 clear_err=0 max_left=0`
  - After: `irq=543 empty=0 overflow=0 queue_full=0 wdg_reset=0 status=15 coord=528 frames=528 read_all=0 read_err=0 clear_ok=543 clear_err=0 max_left=0`
  - Delta: `irq +477` == `status +6` + `coord +471` (`frames +471`,
    `clear_ok +477`, `0` errors, `0` overflows, `0` empty, `max_left=0`).
  - `/proc/interrupts` delta: `s6sy761_irq +477`, `a94000.i2c +2385`,
    **`dsi_isr +487`**, **`msm +1739`** (vs `+5` / `+26` before fixes).
- **Capture metrics (`450` `SYN_REPORT` frames, `2756` evdev events, `12.693 s`)**:
  - Active per-1 s frame rates (incl. finger lifts across 14 swipes):
    `s=0: 96 fr/s`, `s=1: 89 fr/s`, `s=8: 24 fr/s`, `s=9: 63 fr/s`,
    `s=10: 67 fr/s`, `s=11: 72 fr/s`, `s=12: 39 fr/s`.
  - Per-10 s buckets: `[0,10)s`: `1668 ev` (`166.8/s`), `272 fr` (`27.2/s`);
    `[10,20)s`: `1088 ev` (`108.8/s`), `178 fr` (`17.8/s`).
  - Continuous deltas (`<=50 ms`, `n=436/449`): `min=4.338`, `p10=5.234`,
    **`median=5.509 ms` (`181.50 Hz`)**, **`avg=5.823 ms` (`171.72 Hz`)**,
    `p90=5.815`, `max=27.505 ms`; `418/449` (`93.1%`) in `(4, 7] ms`;
    **`0` sub-1 ms split frames**.
  - **Intra-touch (`BTN_TOUCH=1`) gaps `>100 ms`**: **`0`**; **`>500 ms`**:
    **`0`**. (Only `1` inter-touch pause `>500 ms`: `6846.9 ms` between swipe
    batches while `BTN_TOUCH=0`.)
  - Coordinates: `X=445..4614` (`0/389` out of bounds), `Y=24..11951`
    (`0/392` out of bounds). Pressure: `10/32.0/32.3/51` (`0/285` zeros).
    `BTN_TOUCH`: `28` transitions (14 clean down/up pairs).
- Note: one startup Adreno 650 `hangcheck recover!` (`t=16.1 s`, `fence 427`,
  `status 00800005`) occurred and recovered cleanly (`rbbm-status: 0x00000000`,
  `last-fence==retired-fence==2288`); zero touch/I2C/DSI errors.

### Remaining open items

- Owner confirmation on keeping `1080x2400@90Hz` as default in
  `/etc/deck/keel.ini` (60 Hz backup at `/root/keel.ini.60hz.bak`).
- Optional owner test of `s6sy792_report_rate` (`0x40`) / `s6sy792_game_mode`
  (`0x45`) non-zero values if rate above native `~180 Hz` is desired.
- `#23` Wi-Fi authenticated `iperf3` LAN throughput test (runtime credentials
  only, never committed; `iperf3` is installed on-device, absent on host).
- `#24` physical button press test.

## 2026-12-20 (18:09–18:21 UTC) — `#24` no-lock-screen boot verified + `#20` 10-min 90 Hz stability (`2ba045403`)

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`timeout 60`, `reboot bootloader` between boots; `abl`/`ocdt`/`xbl`/`vbmeta`/
`dtbo`/`boot`/GPT untouched, backups verified).
Kernel: `7.3.9-g2ba045403740 #18 SMP PREEMPT Sun Dec 20 19:00:07 CET 2026`
(`boot-touch-drain-2ba045403.img`, SHA-256
`00edaf3673c4c2d7f617e638dfdb46941c724d1c9bd9fb99c8c565b17f806875`).
No SSIDs, BSSIDs, or credentials are recorded or committed.

### `#24` — Persistent lock-screen removal (no binary patching)

- Checked `deck/src/{main,lockscreen,screen-saver-manager}.c`:
  - `deck --unlocked` (`-U`) skips `phosh_shell_lock()` at startup.
  - `org.gnome.desktop.screensaver lock-enabled=false` prevents idle/power-button
    `SetActive` calls from locking (`screen_saver_set_active(self, TRUE,
    self->lock_enabled)`).
  - `mobi.phosh.shell.lockscreen require-unlock=false` hides the PIN/password
    box even if an explicit D-Bus `org.gnome.ScreenSaver.Lock` call occurs.
- Installed on `/dev/sda11`:
  - `/usr/local/sbin/omnipha-ui-start.sh`: updated to
    `exec /usr/libexec/deck --unlocked >/tmp/deck.log 2>&1` (syntax verified
    with `sh -n`; backup at `/root/omnipha-ui-start.sh.locked.bak`).
  - `/usr/share/glib-2.0/schemas/99_cph2207-nolock.gschema.override` compiled
    with `glib-compile-schemas /usr/share/glib-2.0/schemas/` (applies even
    under `GSETTINGS_BACKEND=memory` and for root/any user session):
    `org.gnome.desktop.screensaver` `lock-enabled=false`,
    `idle-activation-enabled=false`; `org.gnome.desktop.lockdown`
    `disable-lock-screen=true`; `org.gnome.desktop.session`
    `idle-delay=uint32 0`; `mobi.phosh.shell.lockscreen` `require-unlock=false`.
- Extra 4-min wait for a second 60 s recording (`task-291`, before reboot) saw
  `s6sy761_irq +0`; persistent `/root/touch-2ba045403.yaml` (`241185` B, `450`
  frames, `2756` events, `0` intra-touch gaps `>100 ms`/`>500 ms`, `181.50 Hz`
  median) remained intact across reboot.

### Verified post-reboot unlocked home, 2-min idle, & 10-min 90 Hz DSI stability

- Single reboot (`reboot-mode bootloader` -> `fastboot -s 1c2d57cb reboot
  bootloader` -> `fastboot -s 1c2d57cb boot`, `6 s` to NCM):
  - `SYS=running`, `mb014-net-watchdog.service` (`Result=success`,
    `ExecMainStatus=0`), process running `/usr/libexec/deck --unlocked`.
  - All 5 compiled gschema defaults verified on live boot.
  - `org.gnome.ScreenSaver.GetActive` returned **`(false,)`** immediately
    after boot, at `t=120.3 s` (2-min idle), and at every 60 s sample through
    **`t=602.3 s`**.
  - Screenshots visually verified unlocked `deck` shell at boot
    (`/root/shot-unlocked-boot.png`, `58K`) and after 2 min idle
    (`/root/shot-unlocked-idle2m.png`, `59450` B) — no lock screen, no PIN
    prompt (screenshots kept off git).
- **10-min 90 Hz DSI stability on `7.3.9-g2ba045403740` (`602.3 s`, 11 samples @ 60 s)**:
  - `baseline_err_lines=0`, **`new_errs=0` at every sample** (zero GPU
    faults/hangchecks, zero DSI/DPU/I2C errors on this boot).
  - `ui=active`, `dsi=enabled`, `pclk0=87047852`, `byte0=65285888`, `bl=400`,
    `rbbm-status=0x00000000`, `last-fence==retired-fence` (`3 -> 21`).
  - `stats`: `irq=116 empty=0 overflow=0 queue_full=0 wdg_reset=0 status=7
    coord=109 frames=109 read_all=0 read_err=0 clear_ok=116 clear_err=0
    max_left=0`.

## 2026-12-20 (18:25–18:41 UTC) — Session 3: Wi-Fi route race fix, reboot-verified unlock, 10-min 90 Hz, and USB `soft_connect` persistence

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`timeout 60`, `reboot bootloader` between boots; no boot-critical flashes).
Kernel: `7.3.9-g2ba045403740 #18 SMP PREEMPT Sun Dec 20 19:00:07 CET 2026`
(`boot-touch-drain-2ba045403.img`, SHA-256
`00edaf3673c4c2d7f617e638dfdb46941c724d1c9bd9fb99c8c565b17f806875`).
No SSIDs, BSSIDs, MACs, or credentials are recorded or committed.
Touch (`#24`) is closed per owner confirmation (not re-tested here).

### Wi-Fi persistence & `mb014-usb-net.sh` rescue-route metric fix

- Existing pre-configured NetworkManager Wi-Fi profile (`0600`, `349` B,
  `autoconnect=yes`, `autoconnect-priority=10`, `ipv4.route-metric=400`,
  `ipv6.route-metric=400`) was left completely untouched (no recreation or
  duplication).
- **Boot race found & fixed**: on the pre-fix boot, `mb014-usb-net.service`
  ran before `wlp1s0` finished associating (`t=7.71 s`) and installed
  `default via 172.16.42.2 dev usb0` at **metric `0`**, beating Wi-Fi's
  `metric 400` default route (and exiting early before `dnsmasq` /
  `DEBIAN-PERSISTENT-READY` when Wi-Fi happened to be up first).
- Updated `/usr/local/sbin/mb014-usb-net.sh` (backup at
  `/root/mb014-usb-net.sh.bak`, syntax checked with `sh -n`, re-run
  idempotency verified) to delete any metric-`0` `usb0` default route and
  install `default via 172.16.42.2 dev "$IFACE" metric 1000` as rescue-only
  fallback (never exiting early before `dnsmasq` / ready marker).
- **Verified across one clean reboot** (`reboot-mode bootloader` ->
  `fastboot reboot bootloader`, devnum `125 -> 126` in `7 s` ->
  `fastboot boot`, `OKAY 2.556 s / 0.092 s`, NCM in `6 s`, SSH in `2 s`):
  - `systemctl is-system-running = running`, `mb014-net-watchdog.service`
    `Result=success` / `ExecMainStatus=0` (disarmed at `t=7.53 s`),
    `/sys/fs/pstore` empty.
  - Same single NM Wi-Fi profile UUID persisted; `wlp1s0` auto-associated at
    `t=7.71 s` (`connected`).
  - `ip -4 route show`: Wi-Fi `metric 400` active default route; `usb0`
    `metric 1000` rescue-only fallback; `ip route get 1.1.1.1` routed via
    `wlp1s0` at boot and at every 60 s sample through `t=603.6 s`.
  - `ping -c 3 -W 3 1.1.1.1`: `3/3`, `0%` loss, `19.7 / 58.3 / 127.4 ms`;
    DNS (`deb.debian.org`) resolved cleanly.
  - Note: observed `wlp1s0` `power_save: on` (left unchanged to avoid editing
    the existing NM profile); LAN `ping` to host over Wi-Fi saw elevated
    RTT (`613–1752 ms`) at `-75 dBm`.

### Unlocked boot, 10-min idle non-relock, & 90 Hz panel stability

- Compiled gschema override (`99_cph2207-nolock.gschema.override`, all 5 keys)
  and `/usr/libexec/deck --unlocked` persisted across reboot.
- `org.gnome.ScreenSaver.GetActive` returned **`(false,)`** immediately after
  boot and at every 60 s sample through **`t=603.6 s`**.
- Screenshots visually verified unlocked `deck` home (Wi-Fi icon up, clock
  updated post-NTP, no lock screen, no PIN prompt):
  `/root/shot-s3-boot.png` (`22K`, `19:59` pre-NTP),
  `/root/shot-s3-idle2m.png` (`22K`, `18:31`),
  `/root/shot-s3-idle10m.png` (`23K`, `18:39`). (Kept off git.)
- **10-min 90 Hz DSI stability (`/root/s3-stability-10m.log`, `603.6 s`,
  11 samples @ `60 s`)**:
  - `keel.ini` `DSI-1`: `mode = 1080x2400@90Hz`.
  - `baseline_err_lines=12` (pre-pivot `ramoops`/cmdline strings, early
    `DSI PLL(0)` `clk_core_disable`/`unprepare` warnings at `0.51 s`, and
    pre-rootfs `a650_sqe.fw` load attempt before success at `4.24 s`).
  - **`new_errs=0` at every sample** (no new `dmesg` lines after `14.31 s`;
    zero GPU hangchecks/faults, zero DSI/DPU/I2C/touch/Wi-Fi errors).
  - `ui=active`, `dsi=enabled`, `pclk0=87047852`, `byte0=65285888`, `bl=400`,
    `rbbm-status=0x00000000`, `last-fence == retired-fence`
    (`4294967159 -> 4294967174`), `udc=configured`, `def_dev=wlp1s0`.

### USB gadget (`usb0` NCM) disconnect/reconnect persistence (`soft_connect`)

- Tested `/sys/class/udc/a600000.usb/soft_connect` (`disconnect`, `3 s`,
  `connect`, `5 s`; log `/root/s3-usb-replug-sim.log`):
  - **PRE**: `18d1:d001` (`devnum=127`), `udc_state=configured`, `usb0`
    `172.16.42.1/24` `UP`, `dnsmasq` PID `426`, host `172.16.42.2/24`
    (`valid_lft 3628123s`, prior initramfs lease).
  - **DISCONNECTED**: host dropped `18d1:d001`; `udc_state=not attached`,
    `usb0` `NO-CARRIER` `DOWN` while keeping `172.16.42.1/24` and `dnsmasq`
    PID `426` alive; `usb0` route marked `linkdown`; `wlp1s0` default route
    untouched.
  - **RECONNECTED**: host re-enumerated `18d1:d001` (`devnum=002`) in `3 s`;
    `dnsmasq` PID `426` issued a fresh 12 h DHCP lease (`DHCPDISCOVER` ->
    `DHCPOFFER` -> `DHCPREQUEST` -> `DHCPACK` at `18:40:37`, host
    `valid_lft 43198s`, lease persisted in `/run/dnsmasq/usb0.leases`);
    `udc_state=configured`, `usb0` `UP`, `172.16.42.1/24` intact, `wlp1s0`
    `metric 400` still default route, `usb0` `metric 1000` rescue restored,
    SSH reconnected cleanly.
- **Not tested remotely**: physical USB-C cable unplug/replug (VBUS/CC/PHY
  hardware path requires physical access).

## 2026-12-20 (18:45–18:52 UTC) — `#25` battery/charging (`bq28z610-0` + read-only `pm8150b-charger`)

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted),
persistent Debian `trixie` (`cph2207`) on `/dev/sda11` (`fastboot boot` only,
`timeout 60`, `reboot bootloader` between boots; no boot-critical flashes).
Kernel: `7.3.9-gd4fa6edb0aec #19 SMP PREEMPT` (branch `mb014-bringup`, commits
`6d527c058` and `d4fa6edb0`, `boot-batt-d4fa6edb0.img`, SHA-256
`e4b96a1247772fa5635c1f9d951611e82c89d6ce0910fb0adcbd2cea6699c2b0`).
No SSIDs, BSSIDs, MACs, or credentials are recorded or committed.
Touch (`#24`) and Wi-Fi NM profile remain untouched.

### Hardware finding (why `pm8150b_fg` / `pm8150l` / `qcom_smbx` were not used)

- Stock `dtbo26.dts` and live PM8150B regmap (`0-02`) prove CPH2207 (`20828`,
  2S dual-cell 4500 mAh / 2×2225 mAh SuperVOOC 2.0) does **not** use
  `pm8150b_fg` (`qpnp,fg` has `status = "disabled"` in `dtbo26.dts`; live regs
  `4009=4a`, `400a=4a`, `4106..411b=00`), and `pm8150l` (`pmic@4`/`pmic@5`)
  has no charger or fuel-gauge block.
- Stock `dtbo26.dts` (`qcom,external_gauge`, `qcom,vbatt_num = <2>`,
  `qcom,chg_ctrl_by_vooc`):
  - **Fuel gauge**: `bq27541-battery@55` (`qcom,batt_bq28z610`) on
    `qupv3_se16_i2c` (`&i2c16`, `888000.i2c`, `gpio48`/`49`, `100 kHz`),
    matching upstream `sm8250-oneplus-kebab.dts` (`ti,bq28z610`).
  - **Primary 2S charger**: `mp2650-charger@5c` on `qupv3_se5_i2c` (`&i2c5`,
    `994000.i2c`, `gpio12`/`13`, `400 kHz`); `da9313-divider@68` and
    `rk826_fastcg@0a` share `i2c16`. None of these three have upstream drivers
    in Linux `7.3.9`.
  - **PM8150B `charger@1000`** (`qcom_pm8150b_charger.c`,
    `CONFIG_CHARGER_QCOM_SMB5=y`, not `qcom_smbx.c`/`SMB2`): live
    `CHARGING_ENABLE_CMD` (`0x1042`) is `0x00` (buck charging disabled), while
    USB-in/APSD/Type-C/ADC (`0x110b=95`, `0x1306=01`, `0x1308=01`, `0x1506=04`,
    `usb_in_v_div_16=5.03 V`) are active.
- Required configs were already enabled in `omnipha_sm8250_defconfig` and
  `/home/gregor/mb014-build/.config`: `CONFIG_BATTERY_BQ27XXX=y`,
  `CONFIG_BATTERY_BQ27XXX_I2C=y` (`CONFIG_BATTERY_BQ27XXX_DT_UPDATES_NVM` unset),
  `CONFIG_CHARGER_QCOM_SMB5=y`, `CONFIG_QCOM_SPMI_ADC5=m`,
  `CONFIG_I2C_QCOM_GENI=y`, `CONFIG_QCOM_GPI_DMA=y`.

### Commits

- `6d527c058` (`drivers/power/supply/qcom_pm8150b_charger.c`): add opt-in DT
  boolean `qcom,monitor-only` so boards with an external 2S charger expose
  read-only USB telemetry (`online`, `usb_type`, `voltage_now`, `current_now`,
  `status`, `health`) and plugin/source/ICL IRQs without executing
  `smb5_init_hw()`, `policy_work`, `wdog-bark` pets, `smb5_stop()` suspend, or
  any register/sysfs writes (`property_is_writeable() == 0`, `-EROFS`).
  `checkpatch.pl`: `0` errors, `0` warnings.
- `d4fa6edb0` (`arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`): add
  `battery` (`simple-battery`), enable `gpi_dma0`/`qupv3_id_0`/`i2c5`
  (`400 kHz`, no child driver), `gpi_dma2`/`qupv3_id_2`/`i2c16` (`100 kHz`)
  with `fuel-gauge@55` (`ti,bq28z610`, `monitored-battery = <&battery>`), and
  `pm8150b_charger` with `qcom,monitor-only`. `make W=1`: `0` warnings in
  board DTS (`2` pre-existing in `sm8250.dtsi` and `pm8150b.dtsi`).

### Measured `/sys/class/power_supply`, `upower`, UI & I2C probes

- Booted cleanly (`reboot bootloader` `dev 003 -> 004` in `7 s`, `fastboot boot`
  `2.451 s / 0.092 s`, NCM `6 s`, SSH `2 s`, `is-system-running=running`,
  `mb014-net-watchdog.service` `Result=success`, `/sys/fs/pstore` empty,
  Wi-Fi `wlp1s0` default route intact).
- **`/sys/class/power_supply/bq28z610-0`** (`Battery`, TI):
  `present=1`, `technology=Li-ion`, `health=Good`, `capacity=100`,
  `voltage_now=8556000` -> `8552000` uV (2S pack), `current_now=35000` ->
  `14000` -> `10000` -> `7000` -> `0` uA (`status=Charging` -> `Not charging`),
  `power_avg=300000` uW, `charge_full_design=2225000` uAh,
  `charge_full=1504000` uAh (`67.6%` SOH), `charge_now=1501000` uAh,
  `cycle_count=846`, `temp=281` -> `282` (`28.1–28.2 °C`),
  `time_to_full_now=420` s (while charging).
- **`/sys/class/power_supply/pm8150b-charger`** (`USB`, read-only):
  `online=1`, `usb_type=Unknown [SDP] DCP CDP C PD PD_PPS`,
  `voltage_now=5032512` (`4976464–5044976`) uV, `current_now=0` uA,
  `status=Not charging`, `health=Good`, `charging_enabled=0`,
  `float_voltage_cfg=0x4d (4370000 uV)`. Writing `charging_enabled` failed
  with `Permission denied` (`-r--r--r--`) and PM8150B `0x1042` remained `0x00`.
- **IRQs registered**: `888000.i2c` (IRQ `163`, `633`), `994000.i2c` (IRQ
  `164`, `1`), `usbin-plugin` (`190`), `usbin-icl-change` (`191`),
  `usbin-src-change` (`192`).
- **`upower -d` & `deck` UI**: exposed `battery_bq28z610_0` (`19.066 Wh`
  design, `12.8878 Wh` full, `8.569 V`, `100%`, `charging`),
  `line_power_pm8150b_charger` (`online: yes`), and `DisplayDevice`. Visually
  verified `/root/shot-i25-batt.png` (`22K`, kept off git) shows full-battery
  + charging-bolt icon in `deck`'s top bar.
- **Read-only I2C scan**: `i2c-5 0x5c` (`mp2650`) ACK (`0x80`),
  `i2c-16 0x55` (`bq28z610`) ACK (`0x80`), `i2c-16 0x68` (`da9313`) ACK
  (`0xa1`), `i2c-16 0x0a` (`rk826`) ENXIO (asleep/unpowered).
- **Pending physical test**: wall-charger state transition (unplug laptop
  USB-C -> wait 5 s -> plug wall charger -> wait 10 s -> plug back into
  laptop). Logger `/root/i25-chg-watch.sh` is running (`PID 924`, 30 min cap)
  writing every transition to `/root/i25-chg-watch.log`.

## 2026-12-20 (19:08–19:12 UTC) — `#25` telemetry/register audit, live health check, & GH sync

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted,
backups verified), persistent Debian `trixie` (`cph2207`) on `/dev/sda11`
(`fastboot boot` only; no partition writes).
Kernel: `7.3.9-gd4fa6edb0aec #19 SMP PREEMPT` (same boot, `up 18–20 min`,
base commit `531aec1ce`). No SSIDs, BSSIDs, MACs, or credentials recorded.
Touch (`#24`) remains closed per owner verdict; Wi-Fi NM profile untouched.

### `#25` — Watch-log CV top-off pulse analysis & watcher re-arm

- Full `/root/i25-chg-watch.log` (`18:51:43Z–19:10:10Z`, `90` lines):
  - `pm8150b-charger` stayed `online=1`, `usb_type=SDP`, `status=Not charging`
    throughout (`usb_uv=4842560–5055360` uV; transient `usb_ua=645` / `1295` uA
    ADC noise readings; zero USB disconnects).
  - Observed **8 repeating `~62–103 s` CV top-off / auto-recharge pulses** on
    the 2S pack (`bq28z610-0`, `soc=100`, `temp=279–282`):
    - `18:54:48Z -> 18:55:51Z`: `8833000` uV / `157000 -> 0` uA (`63 s`)
    - `18:56:21Z -> 18:57:23Z`: `8762000` uV / `103000 -> 0` uA (`62 s`)
    - `18:58:07Z -> 18:59:50Z`: `8617000` uV / `80000 -> 0` uA (`103 s`)
    - `19:00:55Z -> 19:01:57Z`: `8831000` uV / `115000 -> 0` uA (`62 s`)
    - `19:02:04Z -> 19:03:06Z`: `8802000` uV / `116000 -> 0` uA (`62 s`)
    - `19:03:48Z -> 19:04:51Z`: `8824000` uV / `136000 -> 0` uA (`63 s`)
    - `19:07:11Z -> 19:08:13Z`: `8762000` uV / `94000 -> 0` uA (`62 s`,
      `usb_uv=4953632 -> 5049120` uV)
    - `19:08:53Z -> 19:09:56Z`: `8551000` -> `8553000` uV / `4000 -> 65000 ->
      0` uA (`63 s`, `usb_uv=4842560` uV dip at onset)
- **IRQs (`up 18 min`)**: `888000.i2c` (`163`: `22227`), `994000.i2c` (`164`:
  `1`), `a94000.i2c` (`165`: `64`), `s6sy761_irq` (`181`: `7`),
  `usbin-plugin` (`190`: `0`), `usbin-icl-change` (`191`: `0`),
  `usbin-src-change` (`192`: `1`).
- Original 30-min watcher (`PID 924`, started `18:51:43Z`, expiring
  ~`19:21:43Z`) was replaced at `19:10:23Z` with a lightweight 4-hour /
  2 MiB-capped watcher (`PID 27092`, 60 s heartbeat + 1 s transition capture,
  appending to `/root/i25-chg-watch.log`).

### Read-only `mp2650@0x5c` (`i2c-5`) & `da9313@0x68` (`i2c-16`) register map

Pure `I2C_RDWR` reads (zero register writes), cross-checked against local
vendor `oplus_hal_mp2650.{h,c}`, `oplus_da9313.{h,c}`, and public DA9313 docs:

| Device / Reg | Raw | Decoded meaning |
|---|---|---|
| `mp2650` `0x00` | `0x1e` | `IIN_LMT1`: `30 × 50 mA = 1500 mA` |
| `mp2650` `0x01` | `0x2d` | `VINDPM`: `45 × 100 mV = 4.5 V` |
| `mp2650` `0x02` | `0x06` | `ICHG_SET`: `6 × 50 mA = 300 mA` |
| `mp2650` `0x03` | `0xa2` | `IPRE`: `10 × 60 = 600 mA`; `ITERM`: `2 × 100 = 200 mA` |
| `mp2650` `0x04` | `0x68` | `VBATT_REG`: `3712.5 + 52 × 12.5 = 4362.5 mV/cell`; `RECHG=100 mV` |
| `mp2650` `0x07` | `0x14` | `BAT_NUM=0` (`2-cell`), `PRECHG_TH=6.8 V`, `OTG_ILIM=1.0 A` |
| `mp2650` `0x08` | `0x16` | `CHG_EN=1`, `NTC_GCOMP_SEL_ORIG=1`, `BFET_EN=1`, `OTG_EN=0` |
| `mp2650` `0x09` | `0x4c` | `CHARGE_TERM_EN=1`, `FAST_CHG_TIMER=12h`, `CHG_TIMER_EN=1`, `WTD_DIS` |
| `mp2650` `0x13` | `0x0f` | Status: `IN_VSYSMIN_NO`, `VIN_PG=1`, `CHG_STAT=CHARGE_TERMINATION`, zero UV/PPM |
| `mp2650` `0x14` | `0x00` | Fault: **none** (NTC/BAT_OVP/input/thermal/safety/OTG/WTD all `0`) |
| `mp2650` `0x15` | `0x1d` | Device revision / config |
| `mp2650` `0x16/17` | `0xc0 0xaa` | `V_BAT` ADC (`raw=683`): `8537.5 mV` (matches `bq28z610-0` `8551 mV`) |
| `mp2650` `0x18/19` | `0x80 0xab` | `V_SYS` ADC (`raw=686`): `8575.0 mV` |
| `mp2650` `0x1a/1b` | `0x00 0x00` | `I_CHG` ADC (`raw=0`): `0.0 mA` |
| `mp2650` `0x1c/1d` | `0x80 0x31` | `V_IN` ADC (`raw=198`): `4950.0 mV` (vendor formula verified) |
| `mp2650` `0x1e/1f` | `0x40 0x11` | `I_IN` ADC (`raw=69`): **`431.25 mA`** (actual USB-C input draw) |
| `mp2650` `0x24/25` | `0xc0 0xc8` | `TEMP` ADC (`raw=803`; formula unimplemented in vendor `.c`) |
| `mp2650` `0x26/27` | `0x40 0x03` | `P_SYS` ADC (`raw=13`): `1625 mW` |
| `mp2650` `0x28/29` | `0x80 0x00` | `I_DSG` ADC (`raw=2`): `25.0 mA` |
| `da9313` `0x01` | `0x01` | `HWID_DA9313` (confirmed Dialog DA9313, not SD77313/MAX7793x) |
| `da9313` `0x04` | `0x03` | `PVC_CTRL`: `PVC_MODE_AUTO` (`bit1=1`, `bit0=1` kept high) |
| `da9313` `0x0c` | `0x01` | `FAULT_LOG` raw value (bits not decoded in vendor header) |
| `da9313` `0x0e` | `0xf6` | `DROP_50mV \| HYST_30mV \| MS_DROP_30mV \| MS_HYST_30mV` |
| `da9313` `0x30` | `0x13` | `VARIANT_ID` (per DA9313 datasheet) |

This explains why `pm8150b-charger` reads `current_now=0` uA while `V_IN` reads
`~5.0 V`: USB-C power enters through `mp2650@0x5c` (`431.25 mA`), not PM8150B's
current-sense shunt.

### `upower -d` & `deck` battery UI audit

- `upower -d` (`1.90.9`) flips cleanly between:
  - `Charging` (`current_now > 0`, `100%`) -> `state: charging`,
    `icon-name: battery-full-charging-symbolic`.
  - `Not charging` (`current_now = 0`, `100%`) -> `state: fully-charged`,
    `icon-name: battery-full-charged-symbolic`.
- `deck/src/battery-manager.c` maps both `UP_DEVICE_STATE_FULLY_CHARGED` and
  `UP_DEVICE_STATE_CHARGING` at `100%` to `battery-level-100-charged-symbolic`
  (visually confirmed in `/root/shot-i25-audit.png`, `23K`, kept off git).
- **Two `deck` UI gaps**: (1) `org.gnome.desktop.interface
  show-battery-percentage` defaults to `false`, hiding numeric `100%` text;
  (2) below `100%`, `battery-manager.c` does not handle
  `UP_DEVICE_STATE_PENDING_CHARGE` (`Not charging` while AC is online).

### Live health audit (`7.3.9-gd4fa6edb0aec`, `up 18 min`)

- **`cpufreq`**: `cpufreq-dt: failed register driver: -17` (`-EEXIST`) is
  benign; `qcom-cpufreq-hw` owns `policy0` (`0..3`, `300–1804.8 MHz`),
  `policy4` (`4..6`, `710.4–2419.2 MHz`), and `policy7` (`7`,
  `844.8–2841.6 MHz`) with `schedutil`.
- **Adreno 650**: early pre-`switch_root` `a650_sqe.fw` `-2` at `0.822 s`,
  loaded cleanly post-root (`qcom/a650_sqe.fw` `4.307 s`, `qcom/a650_gmu.bin`
  `4.308 s`, `GMU firmware v2.1.8` `4.309 s`); zero GPU faults, zero
  hangchecks, zero devcoredumps, `rbbm-status: 0x00000000`,
  `last-fence == retired-fence == 4294967181`.
- **UI**: `omnipha-ui.service` `active`, `Deck ready after 0.34s`, `rudder`
  open fd shows only `Migrating schema to /mobi/phosh/osk/` (zero
  `rudder-osk-dbus-CRITICAL`). Note: `/tmp/deck.log` and `/tmp/rudder.log`
  were unlinked while open (`(deleted)` in `/proc/<pid>/fd/`) after the
  post-NTP clock step from `1970` to `2026`.
- **System / net / watchdog**: `is-system-running=running`,
  `mb014-net-watchdog.service` `Result=success` / `ExecMainStatus=0`,
  `/sys/fs/pstore` empty, `wlp1s0` (renamed from `wlan0`) `connected` and owns
  default route (`metric 400`, `ip route get 1.1.1.1` -> `wlp1s0`), `usb0`
  `metric 1000` rescue route + `a600000.usb` `configured` + `dnsmasq` `PID 454`,
  PM8150B `0x1042` still `0x00`.

### GitHub issue sync (all issues left open)

- `#25`: `issuecomment-7892803022` (full hardware correction, telemetry, watch
  log, `mp2650`/`da9313` maps, `upower`/`deck` audit; wall-charger swap still
  pending physical test).
- `#24`: `issuecomment-7892803386` (no-lock-screen boot + 10-min idle, touch
  closed, live UI health).
- `#23`: `issuecomment-7892803653` (Wi-Fi route metric fix, `soft_connect`
  persistence, `cpufreq-dt` audit).
- `#20`: `issuecomment-7892803928` (10-min 90 Hz DSI stability, post-root
  `a650_sqe.fw`/`a650_gmu.bin` load, zero GPU faults).

## 2026-12-20 (19:38–19:44 UTC) — `#25` `mp2650_telemetry`, `deck` `%` + `PENDING_CHARGE` eval, `/tmp` log fix, & BT/audio inventory

Unit tested: OPPO Find X3 Neo (`CPH2207`, `SM8250` / `kona`, serial redacted,
backups verified), persistent Debian `trixie` (`cph2207`) on `/dev/sda11`
(`fastboot boot` only, `timeout 60`, `reboot bootloader` between boots; no
boot-critical flashes).
Kernel: `7.3.9-g626df16b475b #20 SMP PREEMPT` (branch `mb014-bringup`, commits
`9b9a3f620` and `626df16b4`, `boot-mp2650-626df16b4.img`, SHA-256
`f84847a25fa99469c56e6bbead018f546475d6a63271f6adca4e002879f7ee2b`).
No SSIDs, BSSIDs, MACs, or credentials are recorded or committed.
Touch (`#24`) remains closed; Wi-Fi NM profile untouched.

### Watch log & `/tmp/*.log` root cause / fix

- `/root/i25-chg-watch.log`: watcher `PID 27092` was alive at `up 47 min`
  (`138` lines); no wall-charger swap occurred (`online=1`, `usb_type=SDP`
  throughout). Continuing `~62–103 s` CV top-off pulses peaked at `8854000` uV
  (`19:30:08Z`) / `149000` uA (`19:27:49Z`). Replaced after reboot with
  3-device watcher `PID 807` (`4 h` / `2 MiB` cap, also logging `mp2650`
  `status_reg`, `vin_uv`, `iin_ua`, `vbat_uv`, `ichg_ua`).
- **Root cause of `(deleted)` `/tmp/deck.log` & `/tmp/rudder.log`**:
  `systemd-tmpfiles-clean.timer` fired at `19:05:32 UTC` (15 min post-boot);
  `/usr/lib/tmpfiles.d/tmp.conf` (`q /tmp 1777 root root 10d`) deleted both
  files because they had pre-NTP `1970-01-01` timestamps (`> 10d` old after
  clock stepped to `2026-12-20`).
- **Fix**: installed `/etc/tmpfiles.d/omnipha-ui.conf` (`x /tmp/deck.log`,
  `x /tmp/rudder.log`, verified with `systemd-tmpfiles --clean --dry-run` and
  across reboot).

### `deck` battery UI (`show-battery-percentage` + `PENDING_CHARGE` eval)

- Installed `/usr/share/glib-2.0/schemas/99_cph2207-battery.gschema.override`
  (`org.gnome.desktop.interface show-battery-percentage=true`), compiled with
  `glib-compile-schemas /usr/share/glib-2.0/schemas/`. Persisted across
  `omnipha-ui.service` restart and across reboot; visually verified `100%` +
  battery-charged icon in `/root/shot-i25-pct.png` (`24K`) and
  `/root/shot-i25-mp2650.png` (`24K`, kept off git).
- Evaluated minimal `deck` patch on local branch `fix/battery-pending-charge`
  (commit `c2064af`, branched off untouched `main` `0598b9f`; **not** pushed
  to `omnipha/deck` `main`):
  - `src/battery-manager.c`: treat `UP_DEVICE_STATE_PENDING_CHARGE` alongside
    `UP_DEVICE_STATE_CHARGING` (`2` insertions, `1` deletion) so paused/plugged
    states below `100%` keep the `-charging-symbolic` indicator (and `100%`
    resolves to `battery-level-100-charged-symbolic`).
  - Non-destructive compile check against `/root/src/deck/_build` compile
    flags into `/tmp/battery-manager-pending-test.o`: `COMPILE_RC=0` (`51K`,
    zero warnings). Full `xvfb-run meson test` was not run (`meson`/`ninja`
    absent on host; live `/root/src/deck/_build` left untouched).

### Strictly read-only `mp2650_telemetry` driver (`9b9a3f620` + `626df16b4`)

- **Clear-on-read audit**: vendor `oplus_hal_mp2650.{h,c}` and MPS MP2650
  datasheet confirm `REG13h` (status), `REG15h` (rev), and `REG16h..0x29h`
  (10-bit ADCs) are read-only with no destructive side effects. **`REG14h`
  (`FAULT`) is latched/clear-on-read** (read-twice protocol clears latched
  bits on first read), so the driver **intentionally never reads `REG14h`**
  and contains **zero** I2C register writes.
- Added `drivers/power/supply/mp2650_telemetry.c`
  (`CONFIG_CHARGER_MP2650_TELEMETRY=m`, `checkpatch.pl`: `0` errors; `1`
  expected missing-binding warning for `mps,mp2650`), single-line `.config`
  delta (`+CONFIG_CHARGER_MP2650_TELEMETRY=m`), and `charger@5c`
  (`compatible = "mps,mp2650"`) under `&i2c5` in `sm8250-oppo-cph2207.dts`
  (`make W=1`: `0` board-DTS warnings).
- **Boot-verified on `7.3.9-g626df16b475b`** (`reboot bootloader` `dev -> 007`
  in `7 s`, `fastboot boot` `2.400 s / 0.093 s`, NCM `7 s`, SSH `3 s`):
  - `dmesg`: `mp2650-telemetry 5-005c: read-only telemetry ready (status=0x3b
    rev=0x1d; REG14h fault skipped)` (captured active pulse at probe, settled
    to `0x0f` shortly after).
  - `/sys/class/power_supply/mp2650-charger` (`USB`, read-only): `online=1`,
    `status=Full`, `voltage_now=4900000` uV, `current_now=456250` uA,
    `constant_charge_voltage=8537500` uV, `constant_charge_current=0` uA,
    `power_now=1625000` uW.
  - `/sys/bus/i2c/devices/5-005c/` (all `-r--r--r--`): `vbat_uv=8537500`,
    `vsys_uv=8575000`, `ichg_ua=0`, `vin_uv=4950000`, `iin_ua=475000`,
    `psys_uw=1875000`, `idsg_ua=25000`, `status_reg=0x0f`, `rev_reg=0x1d`.
  - Coexistence verified: `bq28z610-0` (`8555000` uV, `16000` uA, `100%`,
    `Charging`, `charge_full=1355000` uAh / `60.9%` SOH after dynamic IT
    update), `pm8150b-charger` (`online=1`, `usb_type=SDP`, `5031472` uV,
    `0` uA, `0x1042=0x00`), `upower -d` (`DisplayDevice` `100%` `charging`,
    both `line_power_*` `online: yes`), `is-system-running=running`,
    `mb014-net-watchdog.service` `Result=success` (`0`), `/sys/fs/pstore`
    empty, `wlp1s0` default route (`metric 400`), `usb0` `metric 1000` +
    `a600000.usb` `configured`, `omnipha-ui.service` `active`, `/tmp/deck.log`
    and `/tmp/rudder.log` present (not deleted).

### Read-only Bluetooth & Audio inventory (zero writes/binds)

| Subsystem | Present (HW / DTS / config) | Missing / needed |
|---|---|---|
| **Bluetooth (QCA6390)** | `qca6390_pmu` has `bt-enable-gpios = <&tlmm 21>` + `vreg_pmu_btcmx_0p85` (LDO4); `sm8250.dtsi` has `uart6: serial@998000` (`qup_uart6_default`, gpio16–19, matches `dtb12` `qupv3_se6_4uart_pins`); `CONFIG_BT_QCA=m`, `CONFIG_BT_HCIUART=m`, `CONFIG_BT_HCIUART_SERDEV=y`, `CONFIG_BT_HCIUART_H4=y`, `CONFIG_BT_HCIUART_QCA=y` | `uart6` + `bluetooth` serdev node disabled/absent in `sm8250-oppo-cph2207.dts`; `/dev/ttyHS*` & `/sys/bus/serial/devices/` empty; `rfkill` shows only `phy0` (WLAN); `/lib/firmware/qca/` missing on `/dev/sda11` (and absent from `super-ro/vendor-fw/`) |
| **Audio (ADSP / Bolero / WCD938x / amps)** | `adsp_mem` (`0x91b00000`) in board DTS; `smp2p-adsp` + `adsp-rpc-remote-heap` live; `qupv3_id_2` enabled (shares bus with `i2c15`); `dtb12` `i2c@884000` (`&i2c15`) lists `fsa4480@42`, `tfa98xx@35`/`@34` (`vdd=pm8150_s4` `1.8 V`, already `vreg_s4a_1p8`), `ak4376@10` (`pdn=gpio140`); `dtbo26` lists `bolero-cdc`, `swr0/1/2` (`3250000`/`3210000`/`3230000`), `wcd938x-codec` + RX/TX slaves (`wsa881x` entries also appear in MTP-derived `dtbo26`); configs enabled: `QDSP6=y`, `SM8250=m`, `WCD938X{,_SDW}=m`, `TFA987X=m`, `Q6V5_PAS=m`, `SOUNDWIRE_QCOM=m`, `FSA4480=y`, `LPASS_LPI=m`, `PD_MAPPER=y` | `/dev/snd` has only `timer` (no soundcards); `3370000.codec` deferred (`va_macro: unable to get macro clock`); `adsp` (`remoteproc@17300000`), `i2c15` (`fsa4480`/`tfa98xx`/`ak4376`), `bolero`/SoundWire/`wcd938x`/`sound` nodes absent in `sm8250-oppo-cph2207.dts`; `adsp.mbn` missing from `/lib/firmware/qcom/sm8250/oppo/cph2207/` (and `super-ro/vendor-fw/`); `CONFIG_SND_SOC_AK4375` unset (`ak4376` DAC) |

Related issues: `#8`, `#9`, `#10`, `#18`, `#19`, `#20`, `#21`, `#23`, `#24`, `#25`.

## 2026-12-23T01:39Z — Acceptance evidence for `#19`, `#20`, and `#23` (no reboot)

Supervisor-measured on one OPPO Find X3 Neo (`CPH2207EEA`, unit `mb014`,
`SM8250` / `kona`, serial redacted; no root, no flashing, no reboot, no MACs,
SSIDs, BSSIDs, or pairing data). Same boot recorded above:

- **Kernel / boot**: `7.3.9-g626df16b475b` (branch `mb014-bringup`, boot
  `2026-12-20 19:42`, uptime `2d5h57m`).
- **Device identity & cmdline**:
  - `/proc/device-tree/model` = `"Qualcomm Technologies, Inc. kona MTP"`.
  - Cmdline includes `androidboot.prjname=20828`,
    `project_codename=instantnoodle`, `oplus.brand=OnePlus`,
    `console=tty0 fbcon=nodefer`,
    `msm_drm.dsi_display0=qcom,mdss_dsi_oplus20828samsung_amb655x_1080_2400_cmd`,
    `androidboot.panel_err=0`.
  - `omnipha-ui.service`: `active`.

### `#20` — Native DRM display (`card1-DSI-1`) & source backing

- **Measured DRM / fbdev**:
  - `/sys/class/drm`: `card1`, `card1-DSI-1`, `card1-Writeback-1`, `renderD128`.
  - `/sys/class/graphics/fb0` -> `.../ae01000.display-controller/graphics/fb0`.
  - Cmdline:
    `msm_drm.dsi_display0=qcom,mdss_dsi_oplus20828samsung_amb655x_1080_2400_cmd`,
    `androidboot.panel_err=0`.
- **Acceptance path discrepancy**: `#20` acceptance names `/dev/dri/card0`;
  the measured native DRM node is **`card1`**, and the panel connector is
  **`card1-DSI-1`** (`card0` was only the earlier pre-MDSS `simpledrm` node
  from `2026-12-20`).
- **Repo source backing** (unchanged between running commit `626df16b475b` and
  `c8efaebc0425`):
  - `arch/arm64/boot/dts/qcom/sm8250.dtsi`:
    - `mdss: display-subsystem@ae00000` (`qcom,sm8250-mdss`, line `4696`)
    - `mdss_mdp: display-controller@ae01000` (`qcom,sm8250-dpu`, line `4729`)
    - `mdss_dsi0: dsi@ae94000` (`qcom,sm8250-dsi-ctrl`, `qcom,mdss-dsi-ctrl`,
      line `4883`; `mdss_dsi0_out` line `4935`)
    - `mdss_dsi0_phy: phy@ae94400` (`qcom,dsi-phy-7nm`, line `4960`)
  - `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`:
    - `&mdss` (line `517`): `status = "okay";`
    - `&mdss_dsi0` (line `521`): `vdda-supply = <&vreg_l9a_1p2>;`
      (`pm8150_l9`), `status = "okay";`
    - `display_panel: panel@0` (line `526`): `compatible = "oppo,amb655xl08";`,
      `reg = <0>;`, `width-mm = <68>;`, `height-mm = <152>;`,
      `reset-gpios = <&tlmm 75 GPIO_ACTIVE_LOW>;`,
      `vddio-supply = <&vreg_l14a_1p8>;`, `vdd-supply = <&vreg_l13a_3p008>;`,
      `vout-supply = <&vreg_l2c_1p12>;`, `pinctrl-names = "default", "sleep";`,
      `pinctrl-0 = <&panel_reset_default &panel_vout_default
      &panel_avdd_default &panel_vsync>;`,
      `pinctrl-1 = <&panel_reset_suspend &panel_vout_suspend &panel_vsync>;`,
      `panel_in` -> `&mdss_dsi0_out`
    - `&mdss_dsi0_out` (line `560`): `data-lanes = <0 1 2 3>;`,
      `remote-endpoint = <&panel_in>;`
    - `&mdss_dsi0_phy` (line `566`): `vdds-supply = <&vreg_l5a_0p88>;`,
      `status = "okay";`
    - Panel pinctrl states under `&tlmm` (lines `638–689`):
      `panel_avdd_default` (`gpio61`, `gpio`, `drive-strength = <8>`,
      `bias-disable`, `output-high` — marked `UNVERIFIED` in DTS),
      `panel_reset_default` (`gpio75`, `drv 8`, `bias-disable`),
      `panel_reset_suspend` (`gpio75`, `drv 2`, `bias-pull-down`),
      `panel_vout_default` (`gpio8`, `drv 8`, `bias-disable`, `output-high` —
      `output-high` marked `UNVERIFIED` in DTS),
      `panel_vout_suspend` (`gpio8`, `drv 2`, `bias-pull-down`),
      `panel_vsync` (`gpio66`, `mdp_vsync`, `drv 2`, `bias-pull-down`).
  - Panel driver: `drivers/gpu/drm/panel/panel-samsung-amb655x.c` (driver name
    `panel-amb655x`, line `710`; `CONFIG_DRM_PANEL_SAMSUNG_AMB655X=y` in
    `arch/arm64/configs/omnipha_sm8250_defconfig:4932`; `amb655x_of_match` line
    `701` binds `"oppo,amb655xl08"` to `amb655xl08_oppo_desc`, line `682`,
    exposing `1080x2400` at `90 Hz` preferred and `60 Hz`, `68x152 mm`, DSC
    1.1, backlight `max=4095` / `default=400`, `12 ms` supply delays).
- **Panel identity scope**: only what DTS/`STATUS.md` already assert
  (`panel-amb655x` / `AMB655XL08` `1080x2400`). No additional panel identity is
  claimed.
- **Unmeasured / owner- or root-gated**: physical panel visual/camera
  confirmation of console or DRM test pattern on `2026-12-23`; hardware
  confirmation of `panel_avdd_default` (`gpio61`) and `panel_vout_default`
  (`gpio8` `output-high`); reconciliation of `#20` acceptance wording (`card0`
  vs measured `card1`).

### `#19` — Text console & `pstore` (measured halves separated)

- **Text console half (measured)**:
  - Cmdline contains `console=tty0 fbcon=nodefer`.
  - `/proc/consoles` lists `tty0` (and `ramoops-1`).
  - `/sys/class/graphics/fb0` -> `.../ae01000.display-controller/graphics/fb0`.
  - `arch/arm64/configs/omnipha_sm8250_defconfig`: `CONFIG_DRM_SIMPLEDRM=y`
    (line `5002`), `CONFIG_FRAMEBUFFER_CONSOLE=y` (line `5124`),
    `CONFIG_FRAMEBUFFER_CONSOLE_DETECT_PRIMARY=y` (line `5126`),
    `CONFIG_FRAMEBUFFER_CONSOLE_ROTATION=y` (line `5127`),
    `CONFIG_FRAMEBUFFER_CONSOLE_DEFERRED_TAKEOVER` unset (line `5128`).
- **`pstore` / `ramoops` half (measured)**:
  - Mount: `none on /sys/fs/pstore type pstore (rw,relatime)`.
  - Module dir: `/sys/module/ramoops` present (`drivers`, `parameters`,
    `uevent`).
  - Console: `ramoops-1` listed in `/proc/consoles` (`fs/pstore/platform.c:414`
    registers the console under `psinfo->name`; `fs/pstore/ram.c:446` sets
    `.name = "ramoops"`).
  - DTS (`arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts:279-287`):
    `ramoops@b0000000`, `compatible = "ramoops"`,
    `reg = <0x0 0xb0000000 0x0 0x400000>`, `record-size = <0x40000>`,
    `console-size = <0x40000>`, `ftrace-size = <0x40000>`,
    `pmsg-size = <0x200000>`, `no-map;`.
  - `omnipha_sm8250_defconfig:8160-8166`: `CONFIG_PSTORE=y`,
    `CONFIG_PSTORE_COMPRESS=y`, `CONFIG_PSTORE_CONSOLE=y`,
    `CONFIG_PSTORE_PMSG=y`, `CONFIG_PSTORE_RAM=y`; `CONFIG_PSTORE_FTRACE` is
    unset (so `ftrace-size = <0x40000>` is reserved in DTS but unused).
  - Earlier warm-panic persistence (`console-ramoops-0`, `dmesg-ramoops-0`,
    `pmsg-ramoops-0`) was measured on `2026-12-20` at `7.3.9-g03e7c126e8fe`,
    not re-triggered on `7.3.9-g626df16b475b`.
- **Initramfs status-screen half**: **NOT MEASURED on the panel** (earlier
  `2026-12-20` `/dev/vcs1` and `/dev/fb0` hash checks were remote only; not
  upgraded to met).
- **Unmeasured / owner- or root-gated**: owner view or camera capture of
  kernel messages and initramfs status screen on the physical panel;
  warm-panic `pstore` capture/recovery on `7.3.9-g626df16b475b` (reboot-gated).

### `#23` — Debian `trixie` PID 1, `apt`, routes, and watchdog

- **Acceptance 1 (measured; route differs from issue wording)**:
  - PID 1 = `/sbin/init` (`systemd`).
  - `/etc/os-release`: `PRETTY_NAME="Debian GNU/Linux 13 (trixie)"`.
  - Rootfs: `/dev/sda11` (`221G` ext4).
  - `apt-get -s upgrade`: `rc=0`, resolves `login.defs`
    `1:4.17.5-0+deb13u1` and `passwd` from `Debian-Security:13/stable-security`.
  - **Measured route**: `default via 192.168.178.1 dev wlp1s0 metric 400 (UP)`.
    `apt` resolved over **`wlp1s0`**, NOT the NCM (`usb0`) route.
- **Acceptance 2 (measured; link/unit state noted)**:
  - `usb0` retains `172.16.42.1/24` (prior `2026-12-20` boots verified
    key-only SSH on `172.16.42.1`; live SSH reachability over `usb0` was not
    exercised during this `NO-CARRIER` snapshot).
  - `mb014-net-watchdog.service` (600 s boot-time connectivity watchdog) is
    present and exited `Main PID 297 status=0/SUCCESS`, currently
    **`inactive (dead)` since `1970-01-01`** (pre-NTP wall-clock timestamp;
    disarms once healthy at boot).
- **Network / UDC state (`2026-12-23T01:39Z`)**:
  - `default via 192.168.178.1 dev wlp1s0 metric 400 (UP)`
  - `default via 172.16.42.2 dev usb0 metric 1000 linkdown`
  - `usb0` `172.16.42.1/24` `NO-CARRIER`, UDC `state=default`
  - `omnipha-ui.service`: `active`
- **Unmeasured / owner- or root-gated**: `apt` over the NCM (`usb0`) route
  (currently `NO-CARRIER` / UDC `state=default`; requires USB host link); live
  SSH session over `172.16.42.1` on `2026-12-23`; non-simulated `apt-get upgrade`
  (root-gated); physical USB-C cable replug; RAM-loop acceptance wording vs
  persistent `/dev/sda11` boot; post-boot dead-link watchdog trigger (boot-time
  unit is `inactive (dead)` once healthy).

### Discrepancies / contradictions recorded (not edited away)

1. `/proc/device-tree/model` reads `"Qualcomm Technologies, Inc. kona MTP"`,
   whereas `sm8250-oppo-cph2207.dts:40` sets `model = "OPPO Find X3 Neo"`
   (known `dtbo-empty-20828-fixups.img` root-property override).
2. Cmdline reports `androidboot.prjname=20828`,
   `project_codename=instantnoodle`, `oplus.brand=OnePlus`, and
   `msm_drm.dsi_display0=qcom,mdss_dsi_oplus20828samsung_amb655x_1080_2400_cmd`,
   whereas `sm8250-oppo-cph2207.dts` uses `compatible = "oppo,cph2207"` and
   `compatible = "oppo,amb655xl08"` (DTBO 26 `20135` / `AMB655XL08`).
3. `#20` acceptance names `/dev/dri/card0`; measured native DRM node is `card1`
   (`card1-DSI-1`).
4. `#23` acceptance 1 names `apt` over the NCM route; at `2026-12-23T01:39Z`
   the active default route is `wlp1s0` (`metric 400`), while `usb0` is
   `NO-CARRIER` (`metric 1000 linkdown`, UDC `state=default`).
5. `mb014-net-watchdog.service` is `inactive (dead)` since `1970-01-01`
   (pre-NTP wall-clock timestamp; exited `Main PID 297 status=0/SUCCESS`).

## 2026-12-28 `#26` — QCA6390 Bluetooth firmware & `bluez` staging, `rom_ver` derivation, and dtschema re-check

Recorded on one OPPO Find X3 Neo (`CPH2207EEA`, unit `mb014`, `SM8250` /
`kona`, serial redacted), running kernel `7.3.9-g626df16b475b` (branch
`mb014-bringup`, staging runbook commit `e73e0e87a334`,
[bluetooth-firmware-staging.md](bluetooth-firmware-staging.md), measured
unprivileged `2026-12-28T01:13Z-01:16Z` with no reboot, no root, no flashing,
no `dmesg`, no `/lib/firmware` writes, no MACs/SSIDs/BSSIDs/pairing data).
Bluetooth hardware remains unmeasured on the running kernel (`/sys/class/bluetooth/`,
`/sys/bus/serial/devices/`, `998000.serial`, `/lib/firmware/qca` absent;
`rfkill0` = `phy0` WLAN only; `bluez` not installed).

### Staged artifacts (unprivileged; source: `e73e0e87a334`)

| Staged Path | Size (bytes) | SHA-256 |
|---|---:|---|
| `/var/tmp/mb014-fw/qca/htbtfw20.tlv` | `210704` | `3fbe07f93d170b1483c1c7f71bdfd6c98862281bfc10898b8cd537b700f688ec` |
| `/var/tmp/mb014-fw/qca/htnv20.bin` | `5857` | `a4c0cbafc102998805679a2947aa82dd3b0abf1a1c0b372f1630b8ea327e2e8a` |
| `/home/user/.openclaw/workspace/bluez_5.82-1.1_arm64.deb` | `1279600` | `be1d24dd87fd6cd1b45431cd517bf103fffec026aee42fbeab3533633b546ac4` |
| `/var/tmp/mb014-bluez/usr/bin/bluetoothctl` | `670464` | `ddf9221d38e287bc0e85083d77bb91f86b1c31f55bbef9ae767d8161d6b93380` |

### `rom_ver` `0x0200` filename derivation

- `sm8250-oppo-cph2207.dts` sets no `firmware-name` property on
  `qcom,qca6390-bt`, so `qca_uart_setup()` (`drivers/bluetooth/btqca.c:763-777`,
  `792-795`, `885-888`) derives filenames from `soc_ver = get_soc_ver(ver.soc_id,
  ver.rom_ver)` (`drivers/bluetooth/btqca.h:51-52`):
  `rom_ver = ((soc_ver & 0x00000f00) >> 0x04) | (soc_ver & 0x0000000f)`.
- Expected `le16_to_cpu(ver.rom_ver) = 0x0200` (matching `rom_build=0x0200` in
  `htbtfw20.tlv`) yields `rom_ver = ((0x0200 & 0x0f00) >> 4) | (0x0200 & 0x000f) = 0x20`,
  producing `qca/htbtfw20.tlv` and `qca/htnv20.bin` (no board-ID suffix for
  `QCA_QCA6390`).
- Live `ver.soc_id` / `ver.rom_ver` on unit `mb014` remain **unmeasured** until
  a kernel + DTB carrying `7afdfc354eee` is booted.

### dtschema validation re-check (`qcom,qca6390-bt`, DTS unchanged since `2026-12-21`)

- **Unchanged inputs since `2026-12-21`:** `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`
  (last modified `a101e0fef5ee`, `2026-12-21 03:16:26 +0000`; `uart6`/`bluetooth`
  unchanged since `7afdfc354eee`, `2026-12-21 00:16:18 +0000`),
  `Documentation/devicetree/bindings/net/bluetooth/qcom,qca6390-bt.yaml`
  (unchanged since Linux `v7.3.9` import `1dc40cd65935`), and `include/dt-bindings/`
  have zero commits since `a101e0fef5ee` (`2026-12-21`). Therefore this is a
  reproducibility re-check against the unchanged `2026-12-21` validation
  ([dtschema-validation.md](dtschema-validation.md),
  [dtb-pre-existing-findings.md](dtb-pre-existing-findings.md)), **not** a fresh
  validation pass of modified DTS content.
- **Commands (`2026-12-28`, unprivileged, `~/.local/bin/dt-validate` `dtschema 2026.12` on `python3.13`, `/usr/bin/cpp`, `/usr/bin/dtc`):**
  - Preprocessed `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` with
    `/usr/bin/cpp -nostdinc -I include -I arch/arm64/boot/dts -I scripts/dtc/include-prefixes -undef -D__DTS__ -x assembler-with-cpp`
    and compiled with `dtc -O dtb -b 0 -i arch/arm64/boot/dts/qcom` (standard
    unit-address/graph warnings suppressed) into a scratch DTB: `123527` bytes,
    SHA-256 `2ea832166063be437bab654f50e75554b0634a7ff0f660efaf52ca67afb3d4b6`
    (byte-for-byte identical to the `2026-12-21` DTB in `/tmp/cph2207-dtb-findings`).
  - Re-checked against `/tmp/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json`
    (`5793` entries, built `2026-12-21 04:19`, SHA-256
    `95eafc51ef6f50069cd92293012b5b24912d046f98159eb95fc8be918e60f426`, includes
    `http://devicetree.org/schemas/net/bluetooth/qcom,qca6390-bt.yaml`):
    - `dt-validate -s .../processed-schema.json -l qcom,qca6390-bt.yaml <dtb>`: `exit 0`, `0` diagnostics
    - `dt-validate -m -s .../processed-schema.json -l qcom,qca6390-bt.yaml <dtb>`: `exit 0`, `0` diagnostics
    - `dt-validate -s .../processed-schema.json -l qcom,qca6390-bt.yaml --json-output <json> <dtb>`: `exit 0`, `[]`
    - `dt-validate -m -u Documentation/devicetree/bindings -s .../processed-schema.json <dtb>`: `exit 0`, `0` diagnostics
  - Decompiled DTB confirms `serial@998000` (`status = "okay"`) with child
    `bluetooth` (`compatible = "qcom,qca6390-bt"`) and all six `qca6390_pmu`
    supplies (`vddrfacmn`, `vddaon`, `vddbtcmx`, `vddrfa0p8`, `vddrfa1p2`, `vddrfa1p7`).
  - Note: `dtschema 2026.12` exits `0` even on diagnostics, so pass status relies
    on `0` diagnostic lines and `[]` JSON output.

### Remaining gates (`#26`)

- **Root-gated:** install `htbtfw20.tlv` and `htnv20.bin` (`0644 root:root`) into
  `/lib/firmware/qca/`, install `bluez_5.82-1.1_arm64.deb` and enable
  `bluetooth.service`, install matching `/lib/modules/<new-release>/` modules
  (`btqca`, `hci_uart`), and read `journalctl -k` after boot.
- **Host/boot-gated (owner approval & recovery path required):** build and
  `fastboot boot` the `mb014-bringup` kernel + DTB carrying `7afdfc354eee`
  (`uart6` + `qcom,qca6390-bt`), then verify live `ver.soc_id` / `ver.rom_ver`,
  `hci0`, and `rfkill` state/toggling (plus BT scan/pairing).

## 2026-12-28 `#25` — Battery acceptance paths, live sysfs snapshot, and audited `deck` artifact

Recorded on one OPPO Find X3 Neo (`CPH2207EEA`, unit `mb014`, `SM8250` /
`kona`, serial redacted), running kernel `7.3.9-g626df16b475b` (branch
`mb014-bringup`, runbook commit `a95ef196e83e`,
[battery-acceptance-paths.md](battery-acceptance-paths.md), measured
unprivileged `2026-12-28T01:13Z-01:16Z` with no reboot, no root, no flashing,
no `dmesg`, no `/usr/libexec/deck` modification, no USB/NCM or lock-screen
changes, no MACs/SSIDs/BSSIDs/pairing data).

### Acceptance name mapping

`/sys/class/power_supply/battery` and `/sys/class/power_supply/usb` are
**absent** on this unit. The real `power_supply` nodes are:

- `bq28z610-0` (`Battery`, `i2c-16@0x55`)
- `mp2650-charger` (`USB`, `i2c-5@0x5c`, running `mp2650_telemetry` on
  `7.3.9-g626df16b475b`)
- `pm8150b-charger` (`USB`, `qcom,monitor-only`, `charging_enabled=0`)

### Live sysfs snapshot (`2026-12-28T01:15:45+00:00`, source: `a95ef196e83e`)

| Node | Key live values |
|---|---|
| `bq28z610-0` | `status=Not charging`, `capacity=100`, `voltage_now=8562000` uV, `current_now=0` uA, `charge_full=1347000` uAh, `charge_now=1344000` uAh, `charge_full_design=2225000` uAh, `cycle_count=846`, `temp=243` |
| `mp2650-charger` | `online=1`, `status=Full`, `voltage_now=4875000` uV, `current_now=375000` uA, `constant_charge_voltage=8550000` uV, `constant_charge_current=0` uA, `power_now=1875000` uW |
| `pm8150b-charger` | `online=1`, `status=Not charging`, `voltage_now=4996192` uV, `current_now=0` uA, `usb_type=Unknown SDP [DCP] CDP C PD PD_PPS`, `charging_enabled=0`, `float_voltage_cfg=0x4d (4370000 uV)` |

`upower -d` (`1.90.9`, `2026-12-28T01:13Z`): `DisplayDevice` `fully-charged`,
`100%`, `energy-rate=0 W`; `line_power_mp2650_charger` and
`line_power_pm8150b_charger` both `online=yes`; `show-battery-percentage=true`.

### `deck` binary SHA-256 values (install NOT performed; root-gated)

| Path | Size (bytes) | Mode / Owner | SHA-256 | State |
|---|---:|---|---|---|
| `/var/tmp/deck-build-usr/src/deck` | `10991096` | `0700` `user:user` | `f4152cc4f8c6cec781276053addc48f4d9a93902b8f7f700b011c9ff1fcdb61e` | Audited staged build (not installed; root-gated) |
| `/usr/libexec/deck` | `10815864` | `0755` `root:root` | `e32420dcb7d12c32d74b5fc7e6007512d9a00579a6c808d2cdb7e7b0b8a8b174` | Installed pre-fix binary (untouched) |

The `deck` install was **not** performed and remains **root-gated** (along with
installing matching `/lib/modules/<new-release>/` modules when booting the HEAD
kernel). Full `mp2650.c` (`2f93d0bc5399`) and `simple-battery` /
`power-supplies` DT (`fdbe92bf6c2a`) verification remain host/boot-gated;
wall-charger swap and visual `PENDING_CHARGE` check below `100%` remain
owner-measured.

## 2026-12-28 #20 — Display DRM node reconciliation and read-only blanked-panel observation

Measured unprivileged and strictly read-only on one OPPO Find X3 Neo
(`CPH2207EEA`, unit `mb014`, `SM8250` / `kona`, serial redacted) at
`2026-12-28T02:16:44Z`, branch `mb014-bringup` (`848aee154174`). No root, no
flashing, no reboot, no `dmesg`, no `/lib/firmware` or `/usr/libexec/deck`
access, no `modetest`, no DPMS/blank/unblank or backlight writes, no service
restarts/stops (`omnipha-ui.service`, `seatd`, `keel`, `deck`, `rudder`), no
lock-screen or USB changes, and no MACs/SSIDs/BSSIDs/pairing data.

- **Kernel / boot identity**:
  - `uname -r`: `7.3.9-g626df16b475b` (`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026 aarch64`)
  - `/proc/sys/kernel/random/boot_id`: `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`
  - `uptime`: `02:16:44 up 7 days,  6:34,  0 users,  load average: 0.44, 0.21, 0.11`
  - `/proc/uptime`: `628446.41 4960813.03`

### `/dev/dri` listing (modes) and `by-path` symlink targets

```text
/dev/dri:
total 0
drwxr-xr-x  3 root root        100 Jan  1  1970 .
drwxr-xr-x 16 root root       5740 Jan  1  1970 ..
drwxr-xr-x  2 root root         80 Jan  1  1970 by-path
crw-rw----  1 root video  226,   1 Jan  1  1970 card1
crw-rw----  1 root render 226, 128 Jan  1  1970 renderD128

/dev/dri/by-path:
total 0
drwxr-xr-x 2 root root  80 Jan  1  1970 .
drwxr-xr-x 3 root root 100 Jan  1  1970 ..
lrwxrwxrwx 1 root root   8 Jan  1  1970 platform-ae01000.display-controller-card -> ../card1
lrwxrwxrwx 1 root root  13 Jan  1  1970 platform-ae01000.display-controller-render -> ../renderD128
```

### `/sys/class/drm/*` entries

| Entry | Type / target | `status` | `enabled` | `dpms` | `modes` | Notes |
|---|---|---|---|---|---|---|
| `card1` | `../../devices/platform/soc@0/ae00000.display-subsystem/ae01000.display-controller/drm/card1` | `<absent>` | `<absent>` | `<absent>` | `<absent>` | `dev=226:1`, `DEVNAME=dri/card1`, `DEVTYPE=drm_minor` |
| `card1-DSI-1` | `../../devices/platform/soc@0/ae00000.display-subsystem/ae01000.display-controller/drm/card1/card1-DSI-1` | `connected` | `disabled` | `Off` | `1080x2400`, `1080x2400` | `DEVTYPE=drm_connector`, `connector_id=36` |
| `card1-Writeback-1` | `../../devices/platform/soc@0/ae00000.display-subsystem/ae01000.display-controller/drm/card1/card1-Writeback-1` | `unknown` | `disabled` | `On` | `<empty>` | `DEVTYPE=drm_connector`, `connector_id=38` |
| `renderD128` | `../../devices/platform/soc@0/ae00000.display-subsystem/ae01000.display-controller/drm/renderD128` | `<absent>` | `<absent>` | `<absent>` | `<absent>` | `dev=226:128` |
| `version` | regular file (`-r--r--r--`) | `<absent>` | `<absent>` | `<absent>` | `<absent>` | `drm 1.1.0 20060810` |

`card1-DSI-1/modes` prints `1080x2400` twice because `amb655xl08_modes[]`
(`drivers/gpu/drm/panel/panel-samsung-amb655x.c:484-513`) defines two
`1080x2400` modes (`90 Hz` preferred and `60 Hz`), while `modes_show()`
(`drivers/gpu/drm/drm_sysfs.c:279-295`) prints `mode->name`, formatted by
`drm_mode_set_name()` (`drivers/gpu/drm/drm_modes.c:1270-1277`) as `%dx%d`
without refresh rate.

### Backlight node (`/sys/class/backlight/ae94000.dsi.0`)

- Symlink target: `../../devices/platform/soc@0/ae00000.display-subsystem/ae94000.dsi/ae94000.dsi.0/backlight/ae94000.dsi.0`
- `type`: `raw`
- `max_brightness`: `4095`
- `brightness`: `400`
- `bl_power`: `4` (sysfs mtime `Dec 21 18:20`)
- `scale`: `unknown`
- `actual_brightness`: `rc=1`, exact error:
  `cat: /sys/class/backlight/ae94000.dsi.0/actual_brightness: Invalid argument`

### Acceptance path reconciliation (`card0` vs `card1`)

- **`/dev/dri/card0` does not exist on this unit.**
- **`/dev/dri/card1`** is the `msm_dpu` DRM card node (bound to
  `ae01000.display-controller`, with connector `card1-DSI-1` and render node
  `/dev/dri/renderD128`).
- **Minimal correction** to make the `#20` acceptance path resolvable (issue
  not edited): replace `/dev/dri/card0` with `/dev/dri/card1` or with the
  stable path `/dev/dri/by-path/platform-ae01000.display-controller-card`
  (which resolves to `../card1`).

### Read-only observation: `enabled=disabled` + `dpms=Off` + `bl_power=4` + `brightness=400`

- `omnipha-ui.service` and `seatd.service` are both `active` (live `seatd`
  PID `387`, `keel` PID `458`, `deck --unlocked` PID `489`, `rudder --replace`
  PID `490` observed read-only; no services touched). `/sys/class/graphics/fb0/blank`
  also reads `4` (sysfs mtime `Dec 21 18:20`, matching `bl_power`).
- From kernel source alone, the coexistence of `bl_power=4`, `brightness=400`,
  and `actual_brightness` returning `-EINVAL` is internally consistent with a
  disabled/powered-down panel:
  - `bl_power=4` is `BACKLIGHT_POWER_OFF` (`include/linux/backlight.h:202`;
    same numeric value as `FB_BLANK_POWERDOWN = VESA_POWERDOWN + 1 = 4`,
    `include/uapi/linux/fb.h:311`, `include/uapi/linux/vesa.h:13`).
  - `drm_panel_disable()` (`drivers/gpu/drm/drm_panel.c:327`) calls
    `backlight_disable()` (`include/linux/backlight.h:330-339`), which sets
    `bd->props.power = BACKLIGHT_POWER_OFF` and `BL_CORE_FBBLANK` **without
    altering `bd->props.brightness`** (so `brightness` stays at `400`, matching
    `amb655xl08_oppo_desc.default_brightness = 400` in
    `drivers/gpu/drm/panel/panel-samsung-amb655x.c:690`, while
    `backlight_get_brightness()` at `include/linux/backlight.h:369-375` returns
    `0` whenever `backlight_is_blank()` is true).
  - Reading `actual_brightness` invokes `actual_brightness_show()`
    (`drivers/video/backlight/backlight.c:244-254`) ->
    `amb655x_bl_get_brightness()`
    (`drivers/gpu/drm/panel/panel-samsung-amb655x.c:551-565`) ->
    `mipi_dsi_dcs_get_display_brightness_large()` -> `dsi_host_transfer()`
    (`drivers/gpu/drm/msm/dsi/dsi_host.c:1776-1783`), which returns `-EINVAL`
    immediately when `!msm_host->power_on`.
- **Retraction (superseded by `2026-12-28 #28` below):** this section
  previously stated that the blanked-panel cause could not be established
  read-only. That statement is retracted: the blanked state (`bl_power=4` and
  `fb0/blank=4` at `2026-12-21 18:20:49.93 +0000`) is attributable to the root
  idle-blanking daemon `mb014-screen-blank.service` (active since
  `2026-12-21 18:20:05 UTC`, `MainPID=622290`), whose `AddIdleWatch(300000)`
  handler calls `org.gnome.ScreenSaver.SetActive(true)` and unblanks only from
  `AddUserActiveWatch` `WatchFired` over the root-only `deck` session bus. See
  `2026-12-28 #28` for the re-read evidence, the root-gated recovery command
  set (not executed), and the durable-fix recommendation. Note that root's
  journal for `MainPID=622290` is not readable unprivileged, and
  unblanking/recovery plus visual confirmation remain root-/owner-gated; the
  `2026-12-23` hardware check of `panel_avdd_default` (`gpio61`) and
  `panel_vout_default` (`gpio8`) also remains pending.

## 2026-12-28 #19 — Text console, fbcon, and pstore read-only re-measurement

Measured unprivileged and strictly read-only on the same boot (`CPH2207EEA`,
unit `mb014`, `SM8250` / `kona`, serial redacted) at `2026-12-28T02:16:44Z`,
branch `mb014-bringup` (`848aee154174`), kernel `7.3.9-g626df16b475b`,
`boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`, uptime `7 days, 6:34`
(`628446.41 s`). No root, no flashing, no reboot, no `dmesg`, no display state
changes, no MACs/SSIDs/BSSIDs/pairing data.

### `/proc/consoles` and `/proc/cmdline` (serial redacted)

- `/proc/consoles`:
  ```text
  tty0                 -WU (EC  p  )    4:1
  ramoops-1            -W- (E   p a)
  ```
- `/proc/cmdline` (`androidboot.serialno` redacted):
  ```text
  console=tty0 fbcon=nodefer ignore_loglevel clk_ignore_unused pd_ignore_unused panic=5 oops=panic qcom_pon.panic_mode=bootloader root=UUID=16535d32-2f49-4483-a5e7-e139c5c1ff5c reboot=panic_warm lk_version=V1.0 androidboot.startupmode=hard_reset androidboot.mode=normal printk.disable_uart=1 short_c_feature_sw_status=0 phx_rus_conf.main_on=1 phx_rus_conf.recovery_method=2 phx_rus_conf.kernel_time=240 phx_rus_conf.android_time=250 smooth_soc_switch=0 simcardnum.doublesim=1 androidboot.opt_sim_count=2 saupwk.en=1 androidboot.prjname=20828 esim.status=0 androidboot.verifiedbootstate=orange androidboot.keymaster=1  androidboot.bootdevice=1d84000.ufshc androidboot.fstab_suffix=default androidboot.boot_devices=soc/1d84000.ufshc androidboot.serialno=<redacted> androidboot.baseband=mdm msm_drm.dsi_display0=qcom,mdss_dsi_oplus20828samsung_amb655x_1080_2400_cmd: androidboot.panel_err=0 androidboot.dtbo_idx=0 androidboot.dtb_idx=0 androidboot.mode=fastboot androidboot.recoveryreason=000 androidboot.project_codename=instantnoodle androidboot.hw_version=0 androidboot.rf_version=10 androidboot.prj_version=20828 androidboot.platform_id=356 androidboot.platform_name=SM8250 androidboot.startupmode=hard_reset androidboot.enable_dm_verity=1 androidboot.at_location=factory androidboot.power_cut_test=0 androidboot.secboot=enabled androidboot.battery.absent=false androidboot.rpmb_enable=true androidboot.type=nonrelease androidboot.qe=1 androidboot.prmec=true androidboot.oplus.brand=OnePlus androidboot.cust=0
  ```

### `/sys/class/graphics/*` and `vtconsole`

- `/sys/class/graphics/fb0`:
  - symlink target: `../../devices/platform/soc@0/ae00000.display-subsystem/ae01000.display-controller/graphics/fb0`
  - `device` symlink target: `../../../ae01000.display-controller`
  - `dev`: `29:0` (`/proc/fb`: `0 msmdrmfb`)
  - `name`: `msmdrmfb`
  - `virtual_size`: `1080,2400`
  - `mode`: `<empty>`
  - `modes`: `U:1080x2400p-0`
  - `bits_per_pixel`: `32`
  - `stride`: `4352`
  - `blank`: `4` (matches `bl_power=4` / `FB_BLANK_POWERDOWN` in `2026-12-28 #28`)
  - `state`: `0`
  - `console`: `<empty>`
- `/sys/class/graphics/fbcon`:
  - symlink target: `../../devices/virtual/graphics/fbcon`
  - `virtual_size`, `modes`, `device`: `<absent>`
  - `cursor_blink`: `0`, `rotate`: `0`
- `/sys/class/vtconsole`:
  - `vtcon0`: `name=(S) dummy device`, `bind=0`
  - `vtcon1`: `name=(M) frame buffer device`, `bind=1`

### `/sys/module/fbcon` and `/sys/fs/pstore` (unprivileged state)

- `/sys/module/fbcon`: `ls: cannot access '/sys/module/fbcon': No such file or directory`.
  In this kernel, `CONFIG_FB_CORE=y` and `CONFIG_FRAMEBUFFER_CONSOLE=y`
  (`arch/arm64/configs/omnipha_sm8250_defconfig:5062,5124`), and
  `drivers/video/fbdev/core/Makefile:16` links `fbcon.o` into built-in `fb-y`;
  the corresponding sysfs directory is `/sys/module/fb` (containing
  `parameters/lockless_register_fb`, mode `0400`, unreadable unprivileged:
  `Permission denied`).
- `/sys/fs/pstore`:
  - `/proc/mounts`: `none /sys/fs/pstore pstore rw,relatime 0 0`
  - `ls -ld /sys/fs/pstore`: `drwxr-x--- 2 root root 0 Jan  1  1970 /sys/fs/pstore`
  - `ls -la /sys/fs/pstore`: `ls: cannot open directory '/sys/fs/pstore': Permission denied` (`rc=2`; directory entries unreadable unprivileged)
  - `/sys/module/ramoops`: directory present (`drivers`, `parameters`, `uevent` mode `--w-------`)

### Measured vs not measured on this boot (`2026-12-28`)

- **Measured (read-only software/sysfs state)**:
  - `console=tty0 fbcon=nodefer` present in `/proc/cmdline`.
  - `tty0` (and `ramoops-1`) registered in `/proc/consoles`.
  - `fb0` (`msmdrmfb`, `1080,2400`, `U:1080x2400p-0`, `32 bpp`, `stride=4352`,
    `blank=4`) bound to `ae01000.display-controller`, with `vtcon1` (`frame buffer
    device`) bound (`bind=1`).
  - `/sys/class/graphics/fbcon` present (`cursor_blink=0`, `rotate=0`);
    `/sys/module/fbcon` absent (`fbcon.o` built into `fb-y`, `/sys/module/fb`
    present).
  - `/sys/fs/pstore` mounted (`rw,relatime`, `drwxr-x--- root:root`, contents
    not readable unprivileged) and `/sys/module/ramoops` present.
  - Display panel is currently blanked (`card1-DSI-1` `enabled=disabled`,
    `dpms=Off`, `bl_power=4`, `fb0/blank=4`; see `2026-12-28 #28` below).
- **Not measured on this boot**:
  - **Initramfs status screen is not measured** on this boot (and not measured
    on the panel).
  - **Any panel-visual confirmation** of text console output (kernel messages,
    `tty0`, or initramfs status screen) is **not claimed** and is
    **owner-gated** (and currently blocked by the blanked-panel state — panel
    blanked by `mb014-screen-blank.service`, root-gated unblank per
    `2026-12-28 #28` below; display state change prohibited here).
  - `/sys/fs/pstore` contents (unprivileged `Permission denied`) and warm-panic
    persistence on `7.3.9-g626df16b475b` (reboot-gated; prior warm-panic
    persistence was measured on `2026-12-20` at `7.3.9-g03e7c126e8fe`).

## 2026-12-28 #28 — Blank daemon root cause, root-gated recovery command set, and durable-fix recommendation

Re-read unprivileged (`uid=10000`, `sudo -n` unavailable, no root) and
strictly read-only on one OPPO Find X3 Neo (`CPH2207EEA`, unit `mb014`,
`SM8250` / `kona`, serial redacted) at `2026-12-28T02:45:30Z` (confirming
earlier supervisor evidence on the same boot), branch `mb014-bringup`
(`926e07b9be34`), kernel `7.3.9-g626df16b475b` (`#20 SMP PREEMPT Sun Dec 20
20:40:51 CET 2026 aarch64`), `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`,
uptime `7 days, 7:02`. No flashing, no fastboot, no reboot, no `dmesg`, no
writes to `bl_power`/`brightness`/`fb*/blank`/DPMS, no service
start/stop/restart (`omnipha-ui`, `seatd`, `keel`, `deck`, `rudder`,
`mb014-screen-blank`), no lock-screen or suspend changes, no touch tests, and
no MACs/SSIDs/BSSIDs/pairing data/serials.

### Confirmed read-only evidence

- **DRM connector (`/sys/class/drm/card1-DSI-1`)**: `status=connected`,
  `enabled=disabled`, `dpms=Off`.
- **Backlight (`/sys/class/backlight/ae94000.dsi.0`)**: `bl_power=4`
  (`BACKLIGHT_POWER_OFF`, sysfs mtime `2026-12-21 18:20:49.929534370 +0000`),
  `brightness=400` (mtime `1970-01-01 21:12:55.935999999 +0000`, untouched since
  boot), `max_brightness=4095`; `actual_brightness` returns `Invalid argument`.
- **Framebuffer (`/sys/class/graphics/fb0/blank`)**: `4`
  (`FB_BLANK_POWERDOWN`), sysfs mtime `2026-12-21 18:20:49.933534230 +0000`
  (`4 ms` after `bl_power`, matching `2026-12-21 18:20:49.93 +0000`).
- **Idle-blank daemon unit (`mb014-screen-blank.service`)**:
  - `ActiveState=active`, `SubState=running` since
    `Mon 2026-12-21 18:20:05 UTC`, `MainPID=622290`, `UnitFileState=enabled`
    (`multi-user.target.wants` symlink mtime `2026-12-21 18:17`).
  - `/etc/systemd/system/mb014-screen-blank.service` (mtime
    `2026-12-21 18:18:47.021826049 +0000`): `After=omnipha-ui.service`,
    `Wants=omnipha-ui.service`, `Type=simple`,
    `#User=user (root needed to read the deck session bus from /proc)`,
    `Environment=XDG_RUNTIME_DIR=/run/omnipha`,
    `ExecStart=/usr/local/bin/mb014-screen-blank.sh`, `Restart=on-failure`,
    `RestartSec=10`.
- **Daemon script (`/usr/local/bin/mb014-screen-blank.py`)**: `2952` bytes,
  mode `0755 root:root`, mtime `2026-12-21 18:20:05.271101796 +0000`:
  - `DELAY_MS = 300000` (`5 min`): calls `AddIdleWatch(300000)` on
    `org.gnome.Mutter.IdleMonitor` (`/org/gnome/Mutter/IdleMonitor/Core`) and,
    on `WatchFired`, calls `org.gnome.ScreenSaver.SetActive(true)` (blank
    only; no suspend, no lock).
  - Unblanks **only** when `AddUserActiveWatch()` emits `WatchFired` ->
    `org.gnome.ScreenSaver.SetActive(false)` (single receiver
    `on_watch_dispatch()`; `on_watch_fired()` is dead code). It has no retry
    if `AddUserActiveWatch()` fails, no `SIGTERM`/exit handler to call
    `SetActive(false)`, and no independent wake or control path.
- **Launcher & session-bus permissions (`/usr/local/bin/mb014-screen-blank.sh`)**:
  `432` bytes, mode `0755 root:root`, mtime
  `2026-12-21 18:18:27.880807012 +0000`; extracts `DBUS_SESSION_BUS_ADDRESS`
  from `/proc/$(pgrep -x deck | head -1)/environ` (`-r-------- root:root` on
  PID `489`). `omnipha-ui.service` sets `RuntimeDirectory=omnipha` and
  `RuntimeDirectoryMode=0700`; `/run/omnipha` is `drwx------` (`0700`)
  `root:root`, and accessing `/run/omnipha` or `/run/omnipha/bus` returns
  `Permission denied` for `uid=10000` (supervisor likewise recorded
  `/run/omnipha/bus` as `0700` root-only; unprivileged `uid=10000` cannot
  traverse `/run/omnipha` to `stat` the socket directly). An earlier
  user-visible journal failure at `2026-12-21 18:18:39` (PID `622029`) logged
  `Unable to autolaunch a dbus-daemon without a $DISPLAY for X11` before the
  unit ran as root.
- **UI & logind session state**:
  - `deck` PID `489` (`/usr/libexec/deck --unlocked`), elapsed `7-07:02:55` at
    `2026-12-28T02:45:30Z` (`7d06h` at earlier supervisor read).
  - `/tmp/deck.log` (`1176` bytes, pre-NTP mtime `Jan 1 1970`) records
    `No session for pid 489` (lines 1–2) and
    `GDBus.Error:org.freedesktop.login1.NoSuchSession: No session '1' known`
    (line 12).
  - `loginctl show-session 45`: `Id=45`, `User=10000`, `Name=user`,
    `Service=systemd-user`, `Class=manager`, `Type=unspecified`,
    `State=active`, `Active=yes`, `IdleHint=no`, `IdleSinceHint=0`,
    `CanIdle=no`, `LockedHint=no`. (Session `45` is `uid=10000`'s
    `systemd-user` manager session, not a graphical session for root's `deck`
    PID `489`.)
- **GSettings & compiled no-lock override**
  (`/usr/share/glib-2.0/schemas/99_cph2207-nolock.gschema.override`, confirmed
  live via `gsettings get`):
  - `org.gnome.desktop.session idle-delay` = `uint32 0`
  - `org.gnome.desktop.screensaver idle-activation-enabled` = `false`
  - `org.gnome.desktop.screensaver lock-enabled` = `false`
  - `org.gnome.desktop.lockdown disable-lock-screen` = `true`
  - `mobi.phosh.shell.lockscreen require-unlock` = `false`
- **Prior `2026-12-20` 10-min idle baseline** (already recorded above in
  `2026-12-20 (18:09–18:21 UTC)` and `Session 3 (18:25–18:41 UTC)`):
  `org.gnome.ScreenSaver.GetActive` returned `(false,)` at every 60 s sample
  through `t=602.3 s` and `t=603.6 s`, confirming `deck` does not blank on idle
  by itself. `mb014-screen-blank.service` was added the next day
  (`2026-12-21 18:17–18:20 UTC`).
- **Sleep/suspend targets masked**: `/etc/systemd/system/sleep.target`,
  `suspend.target`, `hibernate.target`, and `hybrid-sleep.target` are all
  symlinked to `/dev/null` (mtime `2026-12-21 18:21:22 UTC`), and all four
  report `inactive`.
- **Root-log limit**: `uid=10000` cannot read root's journal entries for
  `mb014-screen-blank.service` `MainPID=622290`, so the exact `18:20:05..18:20:49`
  `idle -> blank` / `SetActive(True) ok` / `armed resume watch` lines remain
  root-gated to confirm. The `44.7 s` gap between `18:20:05` (service start)
  and `18:20:49.93` (`bl_power=4` and `fb0/blank=4`) is consistent with
  `mb014-screen-blank.py` firing `SetActive(true)` on a session that had
  already accumulated idle time before the daemon restarted (or a prior
  `SetActive(true)` call at `18:20`).

### Root-gated recovery command set (copy-pasteable; NOT executed)

> **NOT executed — root-gated.** Unprivileged `uid=10000` cannot read
> `/proc/489/environ` (`0400 root:root`), access `/run/omnipha` (`0700 root:root`),
> or change display state. Run as `root` only with owner approval. This wakes
> the panel through `deck`'s `org.gnome.ScreenSaver.SetActive(false)` (the exact
> inverse of `mb014-screen-blank.py`) rather than writing `bl_power`/`fb0/blank`
> directly, keeping `deck` and `keel` DRM/DPMS state synchronized. It does not
> modify lock-screen overrides, masked sleep/suspend targets, or USB NCM.

```sh
# Run as root (NOT executed in this package).
set -eu

read_state() {
    printf '=== %s ===\n' "$1"
    printf 'bl_power=%s\n' "$(cat /sys/class/backlight/ae94000.dsi.0/bl_power)"
    printf 'fb0_blank=%s\n' "$(cat /sys/class/graphics/fb0/blank)"
    printf 'dsi_enabled=%s\n' "$(cat /sys/class/drm/card1-DSI-1/enabled)"
    printf 'dsi_dpms=%s\n' "$(cat /sys/class/drm/card1-DSI-1/dpms)"
    loginctl show-session 45 -p LockedHint
}

# 1. Optional: confirm the 2026-12-21 18:20 transition lines in root journal.
journalctl -u mb014-screen-blank.service -n 50 --no-pager

# 2. BEFORE snapshot.
read_state BEFORE

# 3. Unblank via deck's session bus (does not restart omnipha-ui/seatd/keel/deck/rudder).
DECK_PID="$(pgrep -x deck | head -n 1)"
[ -n "$DECK_PID" ] || { echo "deck not running" >&2; exit 1; }
DBUS_ADDR="$(tr '\0' '\n' < "/proc/${DECK_PID}/environ" | sed -n 's/^DBUS_SESSION_BUS_ADDRESS=//p' | head -n 1)"
[ -n "$DBUS_ADDR" ] || { echo "DBUS_SESSION_BUS_ADDRESS missing for deck PID ${DECK_PID}" >&2; exit 1; }

DBUS_SESSION_BUS_ADDRESS="$DBUS_ADDR" gdbus call --session \
    --dest org.gnome.ScreenSaver \
    --object-path /org/gnome/ScreenSaver \
    --method org.gnome.ScreenSaver.GetActive
DBUS_SESSION_BUS_ADDRESS="$DBUS_ADDR" gdbus call --session \
    --dest org.gnome.ScreenSaver \
    --object-path /org/gnome/ScreenSaver \
    --method org.gnome.ScreenSaver.SetActive false
sleep 1
DBUS_SESSION_BUS_ADDRESS="$DBUS_ADDR" gdbus call --session \
    --dest org.gnome.ScreenSaver \
    --object-path /org/gnome/ScreenSaver \
    --method org.gnome.ScreenSaver.GetActive

# 4. AFTER snapshot.
read_state AFTER

# 5. Optional immediate hold (only if preventing re-blanking after 5 min idle
#    while deciding the durable fix; separate from durable mask below):
# systemctl stop mb014-screen-blank.service
```

Expected values (not yet executed):

| Check | Expected BEFORE | Expected AFTER |
|---|---|---|
| `org.gnome.ScreenSaver.GetActive` | `(true,)` | `(false,)` |
| `/sys/class/backlight/ae94000.dsi.0/bl_power` | `4` (`BACKLIGHT_POWER_OFF`) | `0` (`BACKLIGHT_POWER_ON`) |
| `/sys/class/graphics/fb0/blank` | `4` (`FB_BLANK_POWERDOWN`) | `0` (`FB_BLANK_UNBLANK`) |
| `/sys/class/drm/card1-DSI-1/enabled` | `disabled` | `enabled` |
| `/sys/class/drm/card1-DSI-1/dpms` | `Off` | `On` |
| `loginctl show-session 45 -p LockedHint` | `LockedHint=no` | `LockedHint=no` |

*(Wait to verify visually/via camera that the panel lights up with no lock
screen. If `SetActive false` leaves `card1-DSI-1` disabled, inspect
`journalctl -u omnipha-ui.service -n 50 --no-pager` before considering any UI
restart; do not write `bl_power`/`fb0/blank` directly as the primary fix.)*

### Durable-fix recommendation (NOT applied; root-gated)

Two options were evaluated against the binding requirements (**no re-lock on
idle**, **no suspend**, **USB data mode kept working**):

1. **Option A — Mask `mb014-screen-blank.service` (`systemctl mask --now mb014-screen-blank.service`)** *(recommended for bring-up)*:
   - Stops and masks the unit (overriding `multi-user.target.wants` while
     leaving the script on disk for reference) and restores the `2026-12-20`
     baseline (`idle-delay=uint32 0`, `idle-activation-enabled=false`,
     `deck --unlocked`, sleep/suspend targets still symlinked to `/dev/null`).
   - **Trade-off vs "no re-lock on idle"**: lowest risk — removes the only
     component calling `org.gnome.ScreenSaver.SetActive(true)` on idle,
     guarantees zero trapped blank state, requires no changes to `deck`, `keel`,
     `omnipha-ui-start.sh`, `logind`, or `99_cph2207-nolock.gschema.override`,
     and preserves USB NCM untouched. Downside: the AMOLED stays lit
     indefinitely during idle, increasing power draw and OLED burn-in risk on
     long unattended boots.
2. **Option B — Keep idle blanking, but make the daemon resume path independent of `deck`'s session bus**:
   - Decouple activity detection and recovery triggering from `deck`'s
     `org.gnome.Mutter.IdleMonitor` `AddUserActiveWatch` / `/proc/<deck pid>/environ`
     scraping (e.g., watch `/dev/input/event*` power-key/touch events
     directly, add retry on `AddUserActiveWatch()` failure, add a `SIGTERM`
     unblank handler, and provide a local control trigger or run the daemon
     inside `omnipha-ui`'s `dbus-run-session` alongside a compositor-level wake
     path so unblanking works even if `deck` has no logind session or stops
     emitting `WatchFired`).
   - **Trade-off vs "no re-lock on idle"**: retains AMOLED power saving and
     burn-in mitigation without suspend, but widens the failure surface and
     requires careful regression testing — any change involving
     `org.gnome.ScreenSaver`, `omnipha-ui-start.sh`, or `logind` sessions risks
     re-introducing lock/PIN behavior on idle or resume if `lock-enabled=false`,
     `disable-lock-screen=true`, `require-unlock=false`, and `deck --unlocked`
     are not preserved together. Must also re-verify `GetActive` ->
     `SetActive(false)` and USB data mode stay intact.

**Recommendation**: apply **Option A** first (once owner approves the root
step) so display and shell checks are no longer stranded dark and "no re-lock
on idle" stays untouched; pursue Option B only if unattended OLED burn-in/power
saving is needed later. **Neither option was applied in this package.**

## 2026-12-28 #24 — UI stack runtime state on blanked panel (no new visual observation)

Re-read unprivileged (`uid=10000`, `sudo -n` unavailable, no root) and
strictly read-only on the same boot (`CPH2207EEA`, unit `mb014`, `SM8250` /
`kona`, serial redacted) at `2026-12-28T02:45:30Z`, branch `mb014-bringup`,
kernel `7.3.9-g626df16b475b` (`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026
aarch64`), `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`, uptime `7 days,
7:02`. No service start/stop/restart, no display state changes, no lock-screen
or suspend changes, no flashing/reboot/`dmesg`, no touch test protocols, and no
MACs/SSIDs/BSSIDs/pairing data/serials.

- **Visual observation status**: **shell rendering cannot be observed on this
  boot because the panel is blanked per `2026-12-28 #28`** (`card1-DSI-1`
  `connected`/`disabled`/`dpms=Off`, `bl_power=4`, `fb0/blank=4`, caused by
  `mb014-screen-blank.service`; unblank recovery is root-gated and was not
  executed). **No new visual observation is claimed.** The prior `2026-12-20`
  measured rendering result on native DRM AMOLED is unchanged and is not
  downgraded here.
- **Touch status**: **closed** (owner-confirmed; no touch test protocols run).
- **Service states (`systemctl is-active omnipha-ui.service seatd.service`)**:
  - `omnipha-ui.service`: `active` (`running`, `enabled`, `MainPID=447`
    `dbus-run-session`, `ActiveEnterTimestamp=Thu 1970-01-01 21:12:56 UTC`
    pre-NTP)
  - `seatd.service`: `active` (`running`, `enabled`, `MainPID=387`,
    `ActiveEnterTimestamp=Thu 1970-01-01 21:12:55 UTC` pre-NTP)
- **Live UI processes (`ps`, `2026-12-28T02:45:30Z`, all `root`)**:
  - `seatd`: PID `387` (PPID `1`, elapsed `7-07:02:57`): `seatd -g video`
  - `keel`: PID `458` (PPID `447`, elapsed `7-07:02:56`):
    `/usr/bin/keel -C /etc/deck/keel.ini -E sh -c '/usr/bin/rudder --replace >/tmp/rudder.log 2>&1 & exec /usr/libexec/deck --unlocked >/tmp/deck.log 2>&1'`
  - `deck`: PID `489` (PPID `458`, elapsed `7-07:02:55`):
    `/usr/libexec/deck --unlocked`
  - `rudder`: PID `490` (PPID `489`, elapsed `7-07:02:55`):
    `/usr/bin/rudder --replace`
- **`/tmp/deck.log`** (`1176` bytes, `0644 root:root`, pre-NTP mtime
  `Jan 1 1970`, full contents):
  ```text
  phosh-polkit-auth-agent-Message: 21:12:57.630: PolKit failed to properly get our session: No session for pid 489
  phosh-polkit-auth-agent-Message: 21:12:57.630: Auth agent failed to register: No session for pid 489
  phosh-emergency-calls-manager-Message: 21:12:57.876: Disabling emergency calls
  deck-main-Message: 21:12:57.876: Deck ready after 0.33s

  (deck:489): phosh-session-manager-WARNING **: 21:12:57.877: Failed to register client: GDBus.Error:org.freedesktop.DBus.Error.ServiceUnknown: The name org.gnome.SessionManager was not provided by any .service files

  (deck:489): phosh-background-WARNING **: 21:12:58.079: Failed to load background image: Error opening file /usr/share/backgrounds/gnome/blobs-d.svg: No such file or directory

  (deck:489): phosh-background-WARNING **: 21:12:58.081: Failed to load background image: Error opening file /usr/share/backgrounds/gnome/blobs-d.svg: No such file or directory

  (deck:489): phosh-screen-saver-manager-WARNING **: 21:12:58.172: Failed to get session: GDBus.Error:org.freedesktop.login1.NoSuchSession: No session '1' known
  phosh-camera-manager-Message: 21:13:07.871: Giving up connecting to PipeWire, not tracking cameras
  ```
- **`loginctl show-session 45`** (only session in `loginctl list-sessions`):
  `Id=45`, `User=10000`, `Name=user`, `Service=systemd-user`,
  `Class=manager`, `Type=unspecified`, `State=active`, `Active=yes`,
  `IdleHint=no`, `IdleSinceHint=0`, `CanIdle=no`, `LockedHint=no`. Session `45`
  is `uid=10000`'s `systemd-user` manager session, not a graphical logind
  session for root's `deck` PID `489` (which explains `No session for pid 489`
  and `NoSuchSession: No session '1' known` above).
- **Remaining gate**: root-gated unblank and durable fix per `2026-12-28 #28`
  (plus owner visual/camera confirmation afterward if a fresh on-panel shell
  observation is wanted on this boot).

## 2026-12-28 #23 — Single-boot 7d08h soak acceptance record (read-only, no reboot)

Supervisor-verified read-only measurement on the existing boot (no reboot, no
root; `uid=10000`, `groups=10000(user)`, `sudo -n` `rc=1`) on one OPPO Find X3
Neo (`CPH2207EEA`, unit `mb014`, `SM8250` / `kona`, serial redacted) at
`2026-12-28T03:39Z`, re-verified read-only on-device at `2026-12-28T03:42:55Z`.
Branch `mb014-bringup` (`40745ff054b5`), kernel `7.3.9-g626df16b475b`
(`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026 aarch64`). No flashing, no
fastboot, no reboot, no `dmesg`, no display state change (no writes to
`bl_power`/`brightness`/`fb*/blank`/DPMS), no service start/stop/restart
(`omnipha-ui`, `seatd`, `keel`, `deck`, `rudder`, `mb014-screen-blank`), no
lock-screen or suspend changes, no touch actions, and no
MACs/SSIDs/BSSIDs/pairing data/serials.

### Measured soak values (supervisor-verified at `2026-12-28T03:39Z`)

- **`/proc/uptime`**: `633550` s (`7d08h00m` rounded; exact `7d07h59m10s`;
  re-read at `2026-12-28T03:42:55Z`: `633617.27 5001668.07`).
- **`/proc/sys/kernel/random/boot_id`**:
  `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`, unchanged since `2026-12-20 19:42`.
- **`journalctl -b -o short-iso`**:
  - First entry: `2026-12-20T20:05:09+00:00`
  - Last entry: `2026-12-28T03:36:29+00:00` (supervisor-reported continuous
    journal coverage across the boot; see unprivileged scope caveat below;
    re-read at `2026-12-28T03:42:55Z`: last entry
    `2026-12-28T03:42:38+00:00`)
  - `journalctl --disk-usage`: `8M` (`Archived and active journals take up 8M in the file system.`)
- **`journalctl -b -p err`**: `3` lines total, all three from one failed
  `sudo` at `2026-12-20T21:05:49+00:00`:
  ```text
  2026-12-20T21:05:49+00:00 cph2207 sudo[159665]: pam_unix(sudo:auth): conversation failed
  2026-12-20T21:05:49+00:00 cph2207 sudo[159665]: pam_unix(sudo:auth): auth could not identify password for [user]
  2026-12-20T21:05:49+00:00 cph2207 sudo[159665]:     user : user NOT in sudoers ; PWD=/home/user ; USER=root ; COMMAND=/usr/bin/loginctl enable-linger user
  ```
  Zero kernel/driver/service errors appeared in this unprivileged output over
  `7d08h`. **Scope caveat (root/`systemd-journal`-gated):** `uid=10000` is not
  in `adm` or `systemd-journal`, and `journalctl` printed
  `Hint: You are currently not seeing messages from other users and the system. Users in groups 'adm', 'systemd-journal' can see all messages.`
  Accordingly, the journal range above (`2026-12-20T20:05:09+00:00` onward)
  and the zero-error count cover `uid=10000`'s user journal only; system,
  kernel, and root-service journal entries (and `dmesg`) were **not**
  readable unprivileged and remain root-gated.
- **`systemctl is-system-running`**: `running`.
- **`systemctl --failed`**: empty (`0 loaded units listed.`).
- **Active services (`systemctl is-active`)**: `omnipha-ui.service`,
  `seatd.service`, `NetworkManager.service`, and `systemd-journald.service`
  all `active`.
- **PID 1 (`/proc/1/comm`)**: `systemd`.
- **`/etc/os-release`**: `Debian GNU/Linux 13 (trixie)`
  (`DEBIAN_VERSION_FULL=13.8`).
- **Root mount (`findmnt -n -o SOURCE,FSTYPE,OPTIONS /`)**:
  `/dev/sda11 ext4 rw,noatime,errors=remount-ro,stripe=128`.
- **`apt-get -s upgrade`**: `rc=0` (simulation only; real upgrade is
  root-gated), resolves `login.defs` `1:4.17.5-0+deb13u1`
  (`Debian-Security:13/stable-security [all]`) and `passwd`
  `1:4.17.5-0+deb13u1` (`Debian-Security:13/stable-security [arm64]`) — over
  `wlp1s0`, **not** the NCM route.
- **USB NCM route state (unchanged)**:
  - `ip route`: `default via 172.16.42.2 dev usb0 metric 1000 linkdown`
  - `usb0`: `172.16.42.1/24`, `NO-CARRIER`, `state DOWN`
  - Loaded modules: `usb_f_ncm`, `libcomposite`
  - `/sys/class/udc/a600000.usb/state`: `default`

### `#23` acceptance status

- **Met — `#23` item 1 (rootfs-as-PID-1 & soak)**: Debian 13 (`trixie`) ext4
  rootfs on `/dev/sda11` with PID 1 `systemd`, `is-system-running=running`,
  `0` failed units, core services `active`, and `7d08h` single-boot soak on
  `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`.
- **Met — `#23` item 2 (SSH/gadget address present)**: `usb0` retains
  `172.16.42.1/24`, `usb_f_ncm`/`libcomposite` are loaded, and the rescue
  route `default via 172.16.42.2 dev usb0 metric 1000 linkdown` is configured.
  (Live SSH reachability over `usb0` was not exercised during this
  `NO-CARRIER` / UDC `state=default` snapshot; prior `2026-12-20` boots
  verified key-only SSH on `172.16.42.1`.)
- **NOT met — `#23` item 1 (`apt` over the NCM route)**: not measured —
  `usb0` is `NO-CARRIER` / `state DOWN` (UDC `default`), so
  `apt-get -s upgrade` resolved over `wlp1s0`, not `usb0`.
- **Out of scope — `#23` item 3 (persistent rootfs on a data partition)**:
  out of scope for this soak acceptance record (the unit already boots the
  persistent ext4 rootfs on `/dev/sda11`).

### Remaining root-gated / unmeasured items

- System, kernel, and root-service journal inspection (requires root or
  `adm`/`systemd-journal` membership; `dmesg` not executed).
- Real (non-simulated) `apt-get upgrade` (root-gated; not executed).
- `apt` over the NCM (`usb0`) route and physical USB-C cable replug (requires
  physical USB host link; `usb0` is currently `NO-CARRIER`).
- Display/panel state changes remain untouched (see `2026-12-28 #28`).

### 2026-12-28 — Refreshed soak and origin sync (`2026-12-28T05:42:55Z`)

Unprivileged read-only refresh (`uid=10000`, `groups=10000(user)`; no root, no
`sudo`, no flashing, no `fastboot`, no reboot, no `dmesg`, no module load, no
service restart, no device-state change, no panel-visual observation, touch
stays closed, and no MACs/SSIDs/BSSIDs/serials/credentials/pairing data) on
`CPH2207EEA` (unit `mb014`), kernel `7.3.9-g626df16b475b`
(`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026 aarch64`).

- **Measured timestamp (`date -u +%Y-%m-%dT%H:%M:%SZ`)**:
  `2026-12-28T05:42:55Z`.
- **`/proc/uptime`**: `640817.40 5058317.50` (`7d10h00m17s` exact integer
  duration from `640817.40` s; `uptime -s`: `2026-12-20 19:42:38`,
  `uptime -p`: `up 1 week, 10 hours, 0 minutes`).
- **`/proc/sys/kernel/random/boot_id`**:
  `7e4a724c-b619-47d7-a5dd-32b1510a8dfb` (unchanged since `2026-12-20 19:42`).
- **Branch / origin sync (at `2026-12-28T05:42:55Z`, prior to this doc commit)**:
  `mb014-bringup` is in sync with `origin/mb014-bringup` at
  `38b3f312351c0ee682d7b86d5345cd57fd3a563c` (`git rev-parse HEAD`,
  `git rev-parse origin/mb014-bringup`, and
  `git ls-remote origin refs/heads/mb014-bringup` all returned
  `38b3f312351c0ee682d7b86d5345cd57fd3a563c`;
  `git rev-list --left-right --count HEAD...@{u}` returned `0` / `0` (ahead `0`,
  behind `0`);
  `git status --porcelain` had `0` lines).
- **Re-verified runtime & gate state (read-only)**:
  - `/proc/1/comm`: `systemd`; `/etc/os-release`: `Debian GNU/Linux 13 (trixie)`
    (`DEBIAN_VERSION_FULL=13.8`); root mount
    `/dev/sda11 ext4 rw,noatime,errors=remount-ro,stripe=128`.
  - `systemctl is-system-running`: `running`;
    `systemctl --failed --no-legend`: `0` lines.
  - `systemctl is-active`: `omnipha-ui.service`, `seatd.service`,
    `NetworkManager.service`, `systemd-journald.service` all `active`.
  - `mb014-screen-blank.service`: `enabled` and `active` (`#28` blanked-panel
    gate remains active; no panel-visual claim).
  - `loginctl show-session 45`: `Id=45`, `Name=user`, `Type=unspecified`,
    `Active=yes`, `State=active`, `LockedHint=no`.
  - Lock-screen removal intact: `deck` PID `489` running
    `/usr/libexec/deck --unlocked` and
    `/usr/share/glib-2.0/schemas/99_cph2207-nolock.gschema.override` keeps
    `lock-enabled=false`, `idle-activation-enabled=false`,
    `disable-lock-screen=true`, `idle-delay=uint32 0`, and
    `require-unlock=false`.
  - `usb0` (`ip -br addr show usb0` IPv4 / `ip -o link show usb0` /
    `ip route show dev usb0`): `172.16.42.1/24`, `NO-CARRIER`, `state DOWN`;
    routes `default via 172.16.42.2 metric 1000 linkdown` and
    `172.16.42.0/24 proto kernel scope link src 172.16.42.1 linkdown`;
    `/sys/class/udc/a600000.usb/state`: `default`;
    `/sys/module/usb_f_ncm` and `/sys/module/libcomposite` present.
- **`#23` acceptance status (unchanged met/not-met split)**:
  - **Met — rootfs-as-PID-1**: Debian 13 (`trixie`) ext4 rootfs on
    `/dev/sda11`, PID 1 `systemd`, `is-system-running=running`, `0` failed
    units, core services `active`, refreshed single-boot soak `7d10h00m17s`
    (`640817.40` s) on unchanged `boot_id`
    `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`.
  - **Met — gadget address present**: `usb0` retains `172.16.42.1/24`,
    `usb_f_ncm`/`libcomposite` are loaded, and the USB data/rescue route
    `default via 172.16.42.2 metric 1000 linkdown` is intact (live SSH over
    `usb0` requires a USB link).
  - **NOT met — `apt` over the NCM route**: not met / not measured — `usb0` is
    `172.16.42.1/24`, `NO-CARRIER`, `state DOWN` (UDC `state=default`).
  - System/kernel/root-service journal inspection, `dmesg`, real
    `apt-get upgrade`, and physical USB-C cable replug remain gated/unmeasured.

## 2026-12-28 #29 — CPH2207 audio path in board DTS (host-only, device-unverified)

Host-only DTS, defconfig, and schema-validation work on branch `mb014-bringup`
(base commit `994850a5ee48`, date `2026-12-28`, unprivileged, no `sudo`, no
flashing, no `fastboot`, no reboot, no `dmesg`, no service restart, no
display/audio sysfs writes, no lock-screen or suspend changes, no touch action,
and no serials/MACs/SSIDs/BSSIDs/pairing data/credentials).

### Pre-change supervisor-measured baseline (`2026-12-28T04:39Z`, issue `#29`)

Recorded read-only on `CPH2207EEA` (unit `mb014`), kernel
`7.3.9-g626df16b475b`, `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`:

- `/proc/asound/cards`: `--- no soundcards ---`
- `/dev/snd`: `timer` only
- `/sys/class/remoteproc`: empty
- Live DT `remoteproc@17300000`, `soundwire@3250000`/`@3210000`/`@3230000`, and
  `geniqup@8c0000/i2c@884000`: all `status = "disabled"`
- Live DT `/soc@0/sound`: present but empty

### DTS changes (`arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`)

- **Enabled (`status = "okay"`):**
  - `&adsp` (`remoteproc@17300000`):
    `firmware-name = "qcom/sm8250/oppo/cph2207/adsp.mbn";` and explicit
    `memory-region = <&adsp_mem>;` (`/delete-node/ &adsp_mem;` and local
    `adsp_mem: memory@91b00000` kept untouched; verified to resolve to
    `memory@91b00000`).
  - `&i2c15` (`i2c@884000`, `qup_i2c15_default` pins `gpio44`/`gpio45`, outside
    `gpio-reserved-ranges = <28 4>, <40 4>`).
  - `&wsamacro` (`codec@3240000`), `&rxmacro` (`rxmacro@3200000`), and
    `&txmacro` (`txmacro@3220000`), required as `iface` clock providers for
    `swr0`/`swr1`/`swr2`.
  - `&swr0` (`soundwire@3250000`), `&swr1` (`soundwire@3210000`), and `&swr2`
    (`soundwire@3230000`).
  - `&sound` (`qcom,sm8250-sndcard`, `model = "OPPO-Find-X3-Neo-CPH2207"`),
    with SoC-internal Q6ASM frontend links `mm1-dai-link`, `mm2-dai-link`, and
    `mm3-dai-link` enabled (`audio-routing` deferred until backend codecs are
    verified and enabled).
- **Declared with binding-allowed properties only, kept `status = "disabled"`
  pending stock `dtb12`/`dtbo26` confirmation:**
  - `ak4375: audio-codec@10` (`asahi-kasei,ak4375`, `pdn-gpios = <&tlmm 140
    GPIO_ACTIVE_HIGH>`, `#sound-dai-cells = <0>`): stock `dtb12` lists
    `ak4376@10` (`pdn=gpio140`); no `asahi-kasei,ak4376` binding/driver exists,
    `sound/soc/codecs/ak4375.c:559-561` rejects `DEVICEID_AK4376A` with
    `-EINVAL`, `asahi-kasei,ak4375.yaml` requires `avdd-supply` and
    `tvdd-supply` (not recorded in `status-details.md`), and `pdn-gpios` active
    polarity is unverified.
  - `tfa98xx_34: audio-codec@34` and `tfa98xx_35: audio-codec@35`
    (`nxp,tfa9874`, `vddd-supply = <&vreg_s4a_1p8>`, `#sound-dai-cells = <0>`):
    `nxp,tfa987x.yaml` uses `vddd-supply` (not `vdd-supply`) and sets
    `additionalProperties: false` (so `sound-channel` is omitted); exact
    silicon revision (`tfa9872`/`73`/`74` vs other `tfa98xx`), `reset-gpios`
    (OnePlus `gpio91`/`gpio99` not copied), speaker position, and TDM/MI2S
    routing are unverified from the recorded `dtb12` summary.
  - `fsa4480: typec-mux@42` (`fcs,fsa4480`): `fcs,fsa4480.yaml` requires a
    `port` linking to a Type-C controller (`pm8150b_typec` is
    disabled/unproven on CPH2207), `vcc-supply` is not recorded, and `svid` is
    omitted (`additionalProperties: false`).
  - `left_spkr: speaker@0,3` and `right_spkr: speaker@0,4` under `&swr0`
    (`sdw10217201000`, the compatible allowed by `qcom,wsa881x.yaml`;
    `#thermal-sensor-cells = <0>`, `#sound-dai-cells = <0>`,
    `sound-name-prefix`): `status-details.md` notes `wsa881x` appears in
    MTP-derived `dtbo26` while `dtb12` lists `tfa98xx@34`/`@35`; actual
    population, WSA8810 vs WSA8815 (`sdw10217211000`), SoundWire indices, and
    required `powerdown-gpios` (MTP `tlmm 26`/`tlmm 127` not copied) are
    unverified.
  - `wcd_rx: wcd9380-rx@0,4` (`&swr1`) and `wcd_tx: wcd9380-tx@0,3` (`&swr2`),
    both `sdw20217010d00`: slave addresses and port mappings are unverified from
    the recorded `dtbo26` summary (MTP `<2 3 4 5>` vs OnePlus `<2 2 3 4>` differ
    on TX, and `sound/soc/codecs/wcd938x-sdw.c:1167-1179` only sets `is_tx`
    when `qcom,tx-port-mapping` is present).
  - `wcd938x: audio-codec` (`qcom,wcd9380-codec`, `vdd-buck/rxtx/io-supply =
    <&vreg_s4a_1p8>`, `qcom,rx-device = <&wcd_rx>`, `qcom,tx-device =
    <&wcd_tx>`, `#sound-dai-cells = <1>`): `reset-gpios` (MTP/OnePlus `tlmm 32`
    not copied), silicon variant (`wcd9380` vs `wcd9385`), `micbias{1..4}`
    voltages, `vdd-mic-bias-supply` (no `vreg_bob` declared on CPH2207), and
    MBHC thresholds are unverified.
  - Backend DAI links under `&sound` (`wcd-playback-dai-link`,
    `wcd-capture-dai-link`, `wsa-dai-link`, `va-dai-link`) remain
    `status = "disabled"` alongside the disabled codecs/DMIC wiring.

### Defconfig (`arch/arm64/configs/omnipha_sm8250_defconfig`)

- Set `CONFIG_SND_SOC_AK4375=m` (was `# CONFIG_SND_SOC_AK4375 is not set`;
  verified preserved as `CONFIG_SND_SOC_AK4375=m` after
  `omnipha_sm8250_defconfig`).
- Kept `# CONFIG_QCOM_Q6V5_ADSP is not set` and `CONFIG_QCOM_Q6V5_PAS=m`:
  - `drivers/remoteproc/qcom_q6v5_pas.c:1891` (`CONFIG_QCOM_Q6V5_PAS`,
    `drivers/remoteproc/Makefile:30`):
    `{ .compatible = "qcom,sm8250-adsp-pas", .data = &sm8250_adsp_resource },`
  - `drivers/remoteproc/qcom_q6v5_adsp.c:830-836` (`CONFIG_QCOM_Q6V5_ADSP`,
    `drivers/remoteproc/Makefile:28`): matches only `qcom,qcs404-cdsp-pil`,
    `qcom,sc7280-adsp-pil`, `qcom,sc7280-wpss-pil`, and `qcom,sdm845-adsp-pil`.
  - Therefore `CONFIG_QCOM_Q6V5_PAS=m` suffices for `qcom,sm8250-adsp-pas`.
- `# CONFIG_SND_SOC_WSA881X is not set` left unchanged (not requested;
  `wsa881x` slaves stay disabled).

### Host-only verification (`O=/tmp/cph2207-audio`, `dtschema 2026.12`, clang `19.1.7`)

- `make O=/tmp/cph2207-audio ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig`:
  `exit 0` (`CONFIG_SND_SOC_AK4375=m`, `CONFIG_QCOM_Q6V5_PAS=m`,
  `# CONFIG_QCOM_Q6V5_ADSP is not set`).
- `make O=/tmp/cph2207-audio ARCH=arm64 LLVM=1 CHECK_DTBS=y qcom/sm8250-oppo-cph2207.dtb`:
  `exit 0` (`0` errors, `0` warnings; `processed-schema.json` has `5793`
  schemas, including `qcom,sm8150-pas.yaml`, `qcom,soundwire.yaml`,
  `qcom,sm8250.yaml`, `qcom,lpass-{wsa,rx,tx,va}-macro.yaml`,
  `qcom,wcd938x{,-sdw}.yaml`, `qcom,wsa881x.yaml`, `nxp,tfa987x.yaml`,
  `asahi-kasei,ak4375.yaml`, `fcs,fsa4480.yaml`, `qcom,q6dsp-lpass-ports.yaml`,
  `qcom,q6asm-dais.yaml`, and `qcom,q6adm-routing.yaml`).
- `dt-validate -s`, `dt-validate -m -s`, and `dt-validate -m -u --json-output`:
  all `exit 0`, JSON `[]` (`0` findings).
- `make O=/tmp/cph2207-audio ARCH=arm64 LLVM=1 W=1 qcom/sm8250-oppo-cph2207.dtb`:
  `exit 0` (`0` warnings in `sm8250-oppo-cph2207.dts`; only the `2`
  pre-existing `avoid_unnecessary_addr_size` warnings in `sm8250.dtsi:4979` and
  `pm8150b.dtsi:205`).
- Output DTB: `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb`, `126063` bytes,
  SHA-256 `270d376c68a64675135d189decd11af466e3edc4d7108918bdf1896a26f25877`.
- `dtc -I dtb -O dts` verified enabled nodes on the artifact:
  `remoteproc@17300000` (`status = "okay"`,
  `firmware-name = "qcom/sm8250/oppo/cph2207/adsp.mbn"`,
  `memory-region = <0xf2>` -> `memory@91b00000` `0x2500000` `no-map`),
  `i2c@884000` (`status = "okay"`, 4 disabled children),
  `codec@3240000`/`rxmacro@3200000`/`txmacro@3220000` (`status = "okay"`),
  `soundwire@3250000`/`@3210000`/`@3230000` (`status = "okay"`, disabled
  slaves), and `sound` (`qcom,sm8250-sndcard`, `OPPO-Find-X3-Neo-CPH2207`,
  `mm1`-`mm3` enabled, 4 backend links `status = "disabled"`).
- Temporary `/tmp`-only check with disabled audio nodes flipped to `okay`
  (discarded, repo untouched): `0` findings on `audio-codec@34`/`@35`,
  `wcd9380-rx@0,4`/`wcd9380-tx@0,3`, and `sound`; only the documented missing
  required properties appeared on `audio-codec@10` (`avdd-supply`,
  `tvdd-supply`), `typec-mux@42` (`port`/`ports`), `speaker@0,3`/`@0,4`
  (`powerdown-gpios`), and `audio-codec` (`reset-gpios`,
  `qcom,micbias{1..4}-microvolt`, plus cascading `Unevaluated properties`).
- No binding schema was edited.

### Device status — DTS-present / device-unverified (no audio claimed)

- **Audio is DTS-present / device-unverified.** No device-side audio result
  (ADSP start, `/proc/asound/cards` registration, or playback) was measured or
  is claimed.
- **Firmware gate:** `adsp.mbn` is absent from
  `/lib/firmware/qcom/sm8250/oppo/cph2207/` (only `a650_zap.*` is staged
  there), so the ADSP cannot start even after deploying this DTB.
- **Panel gate:** `#28` blanked-panel gate remains active (`card1-DSI-1`
  `disabled`/`dpms=Off`, `bl_power=4`, `fb0/blank=4`, caused by
  `mb014-screen-blank.service`; root-gated unblank pending).

### 2026-12-28 — Publication and PR #27 verification (`38b3f312351c`)

Unprivileged read-only check (`uid=10000`, `groups=10000(user)`; no root, no
`sudo`, no flashing, no `fastboot`, no reboot, no `dmesg`, no module load, no
device-state change, no panel-visual observation, touch stays closed) at
`2026-12-28T05:42:55Z` on `CPH2207EEA` (unit `mb014`), kernel
`7.3.9-g626df16b475b`, `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`:

- **Published commit**: `38b3f312351c0ee682d7b86d5345cd57fd3a563c` (`arm64: dts:
  qcom: sm8250-oppo-cph2207: add audio path and AK4375 config`) was in sync with
  remote prior to this documentation commit:
  - `git rev-parse HEAD`: `38b3f312351c0ee682d7b86d5345cd57fd3a563c`
  - `git rev-parse origin/mb014-bringup`:
    `38b3f312351c0ee682d7b86d5345cd57fd3a563c`
  - `git ls-remote origin refs/heads/mb014-bringup`:
    `38b3f312351c0ee682d7b86d5345cd57fd3a563c`
  - `git rev-list --left-right --count HEAD...@{u}`: `0` / `0` (ahead `0`,
    behind `0`);
    `git status --porcelain`: `0` lines.
- **PR #27 state (`gh pr view 27`)**:
  - `state`: `OPEN`, `baseRefName`: `main`, `headRefName`: `mb014-bringup`
  - `headRefOid`: `38b3f312351c0ee682d7b86d5345cd57fd3a563c` (matches HEAD and
    `origin/mb014-bringup`)
  - Diff stats: `changedFiles`: `24`, `additions`: `4902`, `deletions`: `188`
  - Merge metadata: `mergeable`: `MERGEABLE`, `mergeStateStatus`: `CLEAN`,
    `isDraft`: `false`
  - Audio row present in PR #27 body:
    ``| audio | `DTS-present / device-unverified` (`host-only`) | ... |``
    (referencing `#29`, `38b3f312351c`, `status-details.md` `2026-12-28 #29`,
    absent `adsp.mbn`, `--- no soundcards ---`, `#28` blanked-panel gate, and
    disabled codec/amp/backend nodes).
- **CI / merge guard (`gh pr checks 27`)**: exited `1` with
  `no checks reported on the 'mb014-bringup' branch` (no checks configured).
  Because no automated checks exist on the branch, the
  `**Do not merge automatically**` instruction in the PR #27 body stands as the
  only merge guard.
- **Device-unverified scope re-checked live (`2026-12-28T05:42:55Z`)**:
  - `/lib/firmware/qcom/sm8250/oppo/cph2207/`: only `a650_zap.b00` (`148` B),
    `a650_zap.b01` (`6712` B), `a650_zap.b02` (`1676` B), and `a650_zap.mdt`
    (`6860` B); no `adsp.mbn`.
  - `/lib/firmware/qca`: absent.
  - `/proc/asound/cards`: `--- no soundcards ---`.
  - `/dev/snd`: `timer` only.
  - `/sys/class/remoteproc`: empty.
  - `mb014-screen-blank.service`: `enabled` and `active` (`#28` blanked-panel
    gate unchanged; no panel-visual observation claimed).
  - ADSP remains firmware-gated; no device-side audio claim is made.

### 2026-12-28 — Post-push PR #27 state (966dadecaabc)

Unprivileged read-only check (`uid=10000`, `groups=10000(user)`; no root, no
`sudo`, no flashing, no `fastboot`, no reboot, no `dmesg`, no module load, no
device-state change, no panel-visual observation, touch stays closed) on
`CPH2207EEA` (unit `mb014`), kernel `7.3.9-g626df16b475b`, unchanged
`boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb` (no new soak duration or
timestamp recorded). The preceding
`### 2026-12-28 — Publication and PR #27 verification (38b3f312351c)`
subsection is retained unchanged as the pre-push record.

- **Published commit (prior to this documentation commit)**:
  `966dadecaabc17d116378f119a1f2352c2c9c324` (`docs: cph2207: record #29 PR #27
  publication and #23 7d10h soak refresh`):
  - `git rev-parse HEAD`: `966dadecaabc17d116378f119a1f2352c2c9c324`
  - `git rev-parse origin/mb014-bringup`:
    `966dadecaabc17d116378f119a1f2352c2c9c324`
  - `git ls-remote origin refs/heads/mb014-bringup`:
    `966dadecaabc17d116378f119a1f2352c2c9c324`
  - `git rev-list --left-right --count HEAD...@{u}`: `0` / `0` (ahead `0`,
    behind `0`); `git status --porcelain`: `0` lines.
- **PR #27 state (`gh pr view 27`)**:
  - `state`: `OPEN`, `baseRefName`: `main`, `headRefName`: `mb014-bringup`
  - `headRefOid`: `966dadecaabc17d116378f119a1f2352c2c9c324`
  - Diff stats: `additions`: `5014`, `deletions`: `188`, `changedFiles`: `24`,
    `commits`: `62`
  - Merge metadata: `mergeable`: `MERGEABLE`, `mergeStateStatus`: `CLEAN`,
    `isDraft`: `false`, `updatedAt`: `2026-12-28T06:13:34Z`
  - Body tracking line: ``tracking `mb014-bringup` (`966dadecaabc`) against `main` (`5d069c442e87`, 62 commits, 24 files, +5014/-188).``
- **CI / merge guard (`gh pr checks 27`)**: exited `1` (`rc=1`) with
  `no checks reported on the 'mb014-bringup' branch`. Because no checks are
  reported on `mb014-bringup`, the `**Do not merge automatically**` body line
  is the only merge guard.
- **Device-unverified scope re-checked read-only (no device-side audio
  claim)**:
  - `/lib/firmware/qcom/sm8250/oppo/cph2207/`: only `a650_zap.b00` (`148` B),
    `a650_zap.b01` (`6712` B), `a650_zap.b02` (`1676` B), and `a650_zap.mdt`
    (`6860` B); no `adsp.mbn`.
  - `/lib/firmware/qca`: absent.
  - `/proc/asound/cards`: `--- no soundcards ---`.
  - `/dev/snd`: `timer` only.
  - `/sys/class/remoteproc`: empty.
  - `mb014-screen-blank.service`: `enabled` and `active` (`#28` blanked-panel
    gate unchanged; no panel-visual observation claimed).
  - ADSP remains firmware-gated; no device-side audio claim is made.

## 2026-12-29 #30 — Host-side `tmpfs`/OOM guard for the build path (docs-only)

Host-side documentation and root-gated proposal work on branch `mb014-bringup`
(base HEAD `82c408fbb3da`, `uid=10000`, `sudo -n` `rc=1`, no root, no `sudo`,
no flashing, no `fastboot`, no reboot, no `dmesg`, no service
start/stop/restart/enable/disable, no sysfs/sysctl writes, no display,
lock-screen, suspend, USB data mode, or touch changes). Full record and
copy-pasteable unexecuted proposals are in
[tmpfs-oom-guard.md](tmpfs-oom-guard.md).

### Supervisor-measured incident evidence (`2026-12-29`)

- `findmnt -no FSTYPE,SIZE,USED,AVAIL /tmp` -> `tmpfs 5.6G 4.8G 755.4M`
  (87 % full, RAM-backed; `free -m` Swap 0; `MemTotal` `11687380 kB`).
- Stale out-of-tree build trees at fill time:
  - `/tmp/cph2207-mp2650-build` `4.5G` (`2026-12-21 02:30`)
  - `/tmp/cph2207-pwr-build` `104M`
  - `/tmp/cph2207-bt-build` `104M`
  - `/tmp/cph2207-dtb-findings` `32M`
  - `/tmp/cph2207-dtschema-check` `30M`
  - `/tmp/sup-dtbtest` `30M`
- Journal `2026-12-29 11:35-11:39 UTC` (6 lines reported; 4 verbatim lines
  captured):
  - `A process of this unit has been killed by the OOM killer`
  - `openclaw-gateway.service: Main process exited, code=killed, status=9/KILL`
  - `openclaw-gateway.service: Consumed 15h 44min 43.017s CPU time, 9.7G memory peak`
  - `tmux-spawn-a332e284-...scope: Failed with result 'oom-kill'`
- Worker session lost: `run.exit` = `137`, `run.pipeline` = `0 137 0 0`,
  `sprintcx-agy status` -> `{"state":"absent","reasons":["no-session"]}`.
- Gateway restart facts: `systemctl --user show openclaw-gateway.service` ->
  `NRestarts=1`, `ActiveEnterTimestamp=Tue 2026-12-29 11:37:45 UTC`.

### Supervisor mitigation and live re-read (`2026-12-29`)

- The supervisor reclaimed `4.8G` of stale `/tmp` build trees (the six trees
  listed above) with **no data loss**.
- Supervisor-reported post-cleanup delta: `/tmp` `4.9G -> 110M (2 %)`,
  `MemAvailable` `3.9G -> 9.2G`, kernel worktree unaffected
  (`git status --porcelain` empty, HEAD `82c408fbb3da` ==
  `origin/mb014-bringup`).
- Live re-read (`uid=10000`, `2026-12-29`):
  - `findmnt -no FSTYPE,SIZE,USED,AVAIL /tmp`: `tmpfs  5.6G 134.1M  5.4G`
    (`3%` used via `df -h /tmp`; `/tmp` near-empty; `/tmp/cph2207-audio` `30M`
    from `2026-12-28 04:53` remains untouched).
  - `free -m`: `Mem: 11413 total, 3412 used, 5562 free, 306 shared, 2979
    buff/cache, 8000 available`; `Swap: 0 0 0`.
  - `systemctl --user show openclaw-gateway.service -p NRestarts -p ActiveEnterTimestamp`:
    `NRestarts=1`, `ActiveEnterTimestamp=Tue 2026-12-29 11:37:45 UTC`.
  - `boot_id`: `7e4a724c-b619-47d7-a5dd-32b1510a8dfb` (unchanged, no reboot).

### Build-path guidance and unexecuted hardening proposals

- Disk-backed alternative verified writable by `uid=10000` (read-only check,
  nothing moved/deleted outside `/tmp`): `/var/tmp/mb014-build/<name>` (and
  private option `$HOME/.cache/mb014-build/<name>`) on `/dev/sda11`
  (`221G` total, `15G` used, `196G` avail, `7%`, `ext4 rw`).
- Cross-references pointing at [tmpfs-oom-guard.md](tmpfs-oom-guard.md) added
  near `O=/tmp/...` invocations in [mp2650-build-gate.md](mp2650-build-gate.md)
  and [dtb-pre-existing-findings.md](dtb-pre-existing-findings.md) without
  rewriting historical measurements.
- Proposed only (not written, not applied, root/restart-gated):
  `openclaw-gateway.service` `MemoryHigh=5G`/`MemoryMax=6G`/`OOMScoreAdjust=500`
  (currently `infinity`/`infinity`/`200`), optional `user-10000.slice`
  `MemoryHigh=8G`/`MemoryMax=9G`, `/etc/tmpfiles.d/tmp.conf` `2d` age rule
  (preserving `/etc/tmpfiles.d/omnipha-ui.conf`; `tmpfiles.d(5)` has no
  byte-size cleanup rule), and `/etc/systemd/system/tmp.mount.d/10-size.conf`
  `size=1G` cap.

### 2026-12-29 — #28 `mb014-screen-blank` resume failure analysis and blank-only fix proposal (docs-only)

Host-only analysis and unexecuted root-gated proposal on branch `mb014-bringup`
(base HEAD `45e444a35221`, `uid=10000`, `sudo -n` `rc=1`; no writes outside the
worktree, no `systemctl` state changes, no signals to PID `622290` or PID `489`,
no state-changing D-Bus calls, no reboot, no display/backlight/touch/lock-screen/
suspend/USB changes). Full verbatim evidence, embedded scripts, deploy steps,
and rollback live in
[screen-blank-resume-fix.md](screen-blank-resume-fix.md).

- **Measured incident & live state facts (`2026-12-29T12:20Z–12:22Z`, `CPH2207EEA`, unit `mb014`, kernel `7.3.9-g626df16b475b`, `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`):**
  - `mb014-screen-blank.service`: `enabled`, `active (running)` since
    `Mon 2026-12-21 18:20:05 UTC`, `MainPID=622290`, `NRestarts=0`,
    `CPUUsageNSec=266840000`, `145` voluntary context switches (`State: S`),
    `FragmentPath=/etc/systemd/system/mb014-screen-blank.service`,
    `ExecStart=/usr/local/bin/mb014-screen-blank.sh` (`432` B, `0755 root:root`,
    SHA-256 `2299a073...7cd3`) -> `exec`
    `/usr/local/bin/mb014-screen-blank.py` (`2952` B, `0755 root:root`,
    SHA-256 `44b99c8a...73e6`).
  - Unprivileged `journalctl -u mb014-screen-blank.service --since "2026-12-21"`
    exits `0` with `91` lines from the pre-root failed attempts
    (`18:17:39..18:18:39`: `ModuleNotFoundError: No module named 'dbus'`,
    `AccessDenied: Failed to connect to socket /run/omnipha/bus`,
    `cannot open /proc/489/environ: Permission denied`, and X11 autolaunch
    fallback). Entries for root `MainPID=622290` return `-- No entries --`
    under `uid=10000` (root journal remains root-gated).
  - `/run/omnipha` is `0700 root:root`; `uid=10000`'s session bus
    (`/run/user/10000/bus`) answers `org.gnome.ScreenSaver.GetActive` and
    `org.gnome.Mutter.IdleMonitor.GetIdletime` with `ServiceUnknown`.
  - **Live sysfs discrepancy vs `2026-12-28 #28` / supervisor `12:1xZ` context:**
    while `2026-12-28T02:45:30Z` recorded `card1-DSI-1` `disabled`/`dpms=Off`,
    `bl_power=4` (mtime `2026-12-21 18:20:49.93Z`), `actual_brightness` `EINVAL`,
    and `fb0/blank=4`, live reads at `2026-12-29T12:20:01Z` (re-confirmed
    `12:20:32Z` and `12:22:03Z`) show `card1-DSI-1` `connected`/`enabled`/
    `dpms=On`, `bl_power=0` (inode mtime `2026-12-29 11:41:31.286379251 +0000`),
    `brightness=400`, `actual_brightness=400`, `fb0/blank=4` (`show_blank`
    reports cached `fb_info->blank`, not DRM/Wayland atomic DPMS), and
    incrementing IRQs (`msm` `8365 -> 8383`, `dsi_isr` `2686 -> 2696`). What
    changed `bl_power` `4 -> 0` is unverified unprivileged; `PID 622290` did
    not re-blank the panel over the >40 min since `11:41:31Z`.
- **Root-cause defects & hypotheses:**
  - Proven in `mb014-screen-blank.py`: `set_active(True)` (`L76`) runs before
    `arm_active_watch()` (`L78`), `my_watch = 0` (`L77`) never calls
    `RemoveWatch` (leaking idle watches because `deck`'s
    `idle_notification_idled_cb` does not auto-remove them), `AddUserActiveWatch`
    failure (`L66–69`) returns silently with zero watches armed and no
    retry/unblank/exit (`bus.get_object` at `L51`/`L63` sits outside `try:`),
    `SetActive(False)` is reachable only from `WatchFired(resume_watch)` (no
    `ActiveChanged` sync, no `SIGTERM`/`SIGUSR1` handler, no
    `NameOwnerChanged`/disconnect exit, stale `screensaver` proxy cache), and
    `mb014-screen-blank.sh:5` exports empty `DBUS_SESSION_BUS_ADDRESS` on error.
  - Hypotheses pending root journal: **H1** (`AddUserActiveWatch`/proxy failure
    stranding both watch IDs at `0`), **H2** (`ext_idle_notification_v1(0)`
    never emitted `resumed` without `wl_seat` input or after power-down), and
    **H3** (`deck` `self->active` desync / external wake bypassing daemon;
    `/usr/libexec/deck` already carries `06dc1b1` `on_power_button_pressed` and
    `1bf20ef` `phosh_idle_manager_reset_timers`). `dbus.UInt32` equality,
    watch ID `0`, and `WatchFired` signature match are ruled out.
- **Proposal summary (NOT executed; root-gated):**
  - **Option A** (bring-up default, matching `2026-12-28 #28`):
    `systemctl mask --now mb014-screen-blank.service`.
  - **Option B** (if 5-min idle blanking is wanted): minimal fixed blank-only
    daemon + hardened wrapper embedded verbatim in
    [screen-blank-resume-fix.md](screen-blank-resume-fix.md) (arm-before-blank,
    `RemoveWatch`, retry loop, `ActiveChanged` sync, `NameOwnerChanged`/
    disconnect exit, `SIGUSR1` unblank, `SIGTERM`/`SIGINT` unblank+cleanup;
    no suspend, no lock screen, no re-lock, no touch access). Host-only
    `py_compile`, `sh -n`, and `9/9` in-memory mock tests passed (not run on
    `deck`'s live bus). Deploy, verification (no touch tests), and rollback
    steps are documented and marked `NOT EXECUTED`.
