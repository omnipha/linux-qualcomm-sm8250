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

Related issues: `#10`, `#21`.
