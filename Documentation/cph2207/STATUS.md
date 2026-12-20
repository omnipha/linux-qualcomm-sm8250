# OPPO Find X3 Neo (`CPH2207`) Bring-Up Status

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

Related issues: `#10`, `#21`.
