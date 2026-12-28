# CPH2207 QCA6390 Bluetooth Firmware & `bluez` Staging Runbook (`#26`)

Prepared on `CPH2207EEA` (`OP4F0BL1`, OPPO Find X3 Neo, SM8250, unit `mb014`),
running kernel `7.3.9-g626df16b475b` (`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026 aarch64`),
repo branch `mb014-bringup` at `ed736a2a6b2b` (12 first-parent commits / 16 total
commits ahead of `626df16b475b`), measured `2026-12-28T01:14Z`.

Scope: **unprivileged preparation only**. Nothing under `/lib/firmware`,
`/usr/libexec/deck`, or any root-owned path was modified, `bluez` was not
installed, no reboot or flashing was performed, and no command in the staging
phase depended on `dmesg` (`kernel.dmesg_restrict=1`). On-device Bluetooth
hardware (`hci0`, `uart6`/serdev, live `ver.rom_ver`) remains **unmeasured /
not working** on the running kernel.

## Current On-Device State (`2026-12-28`)

| Check | Result on `7.3.9-g626df16b475b` |
|---|---|
| `/sys/class/bluetooth/` | absent (`No such file or directory`; no `hci0`) |
| `/sys/bus/serial/devices/` | empty |
| `/sys/devices/platform/soc@0/9c0000.geniqup/998000.serial/` | absent (`uart6` + `qcom,qca6390-bt` landed later in `7afdfc354eee`) |
| `/sys/class/rfkill/` | `rfkill0` only (`name=phy0`, `type=wlan`, `state=1`) |
| `/lib/firmware/qca` | absent |
| `bluez` (`dpkg -s bluez`) | not installed |
| Loaded related modules | `rfkill`, `pwrseq_qcom_wcn`, `pci_pwrctrl_pwrseq` |
| `omnipha_sm8250_defconfig` | `CONFIG_BT_QCA=m`, `CONFIG_BT_HCIUART=m`, `CONFIG_BT_HCIUART_SERDEV=y`, `CONFIG_BT_HCIUART_H4=y`, `CONFIG_BT_HCIUART_QCA=y` |
| `sm8250-oppo-cph2207.dts` | `&uart6` enabled (`lines 764-783`) with `compatible = "qcom,qca6390-bt"` and 6 supplies from `qca6390_pmu`; `bt-enable-gpios = <&tlmm 21 GPIO_ACTIVE_HIGH>` kept solely on `qca6390_pmu` (`line 137`) |

## Staged Artifacts (Unprivileged)

All files below were staged without root. Note that the staged firmware files
currently have mode `0600` (umask); the root install commands explicitly set
`0644 root:root`.

| Staged Path | Size (bytes) | SHA-256 | Source |
|---|---:|---|---|
| `/var/tmp/mb014-fw/qca/htbtfw20.tlv` | `210704` | `3fbe07f93d170b1483c1c7f71bdfd6c98862281bfc10898b8cd537b700f688ec` | `https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/plain/qca/htbtfw20.tlv` |
| `/var/tmp/mb014-fw/qca/htnv20.bin` | `5857` | `a4c0cbafc102998805679a2947aa82dd3b0abf1a1c0b372f1630b8ea327e2e8a` | `https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git/plain/qca/htnv20.bin` |
| `/home/user/.openclaw/workspace/bluez_5.82-1.1_arm64.deb` | `1279600` | `be1d24dd87fd6cd1b45431cd517bf103fffec026aee42fbeab3533633b546ac4` | Pre-downloaded Debian 13 (`trixie`) `bluez` `5.82-1.1` `arm64` `.deb` |
| `/var/tmp/mb014-bluez/usr/bin/bluetoothctl` | `670464` | `ddf9221d38e287bc0e85083d77bb91f86b1c31f55bbef9ae767d8161d6b93380` | Extracted via `dpkg-deb -x` from `bluez_5.82-1.1_arm64.deb` into `/var/tmp/mb014-bluez/` (`-rwxr-xr-x`, executable) |

Download response verification (`2026-12-28T01:14:19Z`):

- `htbtfw20.tlv`: `HTTP/2 200`, `content-type: application/octet-stream`,
  `content-length: 210704`, HTTP `etag` / computed git blob SHA-1
  `f7d8aa9b1192892d600fdae732f119d244736e09`.
  TLV header check: `type=1` (`TLV_TYPE_PATCH`), `tlv_len=210700`
  (`tlv_len + 4 == 210704`), `total=210668`, `dlen=210632`, `fver=1`, `sig=0`,
  `dmode=3`, `pid=0x0010`, `rom_build=0x0200`, `patch_ver=0x3ac0`,
  `entry=0x00000000`.
- `htnv20.bin`: `HTTP/2 200`, `content-type: application/octet-stream`,
  `content-length: 5857`, HTTP `etag` / computed git blob SHA-1
  `61732d48eacd260e6489f7903ff5a4c0094d8a82`.
  TLV header check: `type=2` (`TLV_TYPE_NVM`), `tlv_len=5853`
  (`tlv_len + 4 == 5857`), first NVM tag `tag_id=2` (`EDL_TAG_ID_BD_ADDR`),
  `tag_len=6`.
- Upstream `linux-firmware/qca/` tree listing (`2026-12-28`) contains only
  `htbtfw20.tlv` and `htnv20.bin` matching `ht(btfw|nv)[0-9a-f]+\.(tlv|bin)`.
- `/var/tmp/mb014-bluez/usr/bin/bluetoothctl --version` prints
  `bluetoothctl: 5.82`, and `ldd` resolves every shared library dependency.
- All 12 `Depends` packages of `bluez_5.82-1.1_arm64.deb` are already
  installed on this unit (`libasound2t64` `1.2.14-1+deb13u1`, `libc6`
  `2.41-12+deb13u6`, `libdbus-1-3` `1.16.6-0+deb13u1`, `libdw1t64` `0.192-4`,
  `libglib2.0-0t64` `2.84.4-3~deb13u5`, `libreadline8t64` `8.2-6`, `libudev1`
  `257.13-1~deb13u1`, `init-system-helpers` `1.69~deb13u1`, `adduser` `3.152`,
  `kmod` `34.2-2`, `udev` `257.13-1~deb13u1`, `dbus` `1.16.6-0+deb13u1`).
- Debian's `bluez` `5.82-1.1` package also includes `bluetoothctl`, `btmgmt`,
  `btmon`, `hciconfig`, `hcitool`, `usr/libexec/bluetooth/bluetoothd`
  (symlinked from `usr/sbin/bluetoothd`), and
  `usr/lib/systemd/system/bluetooth.service`.

## `rom_ver` Derivation and Expected Filename

In `drivers/bluetooth/hci_qca.c`, `qca_serdev_probe()` reads the optional
`firmware-name` DT string array (`lines 2419-2420`) into
`qcadev->firmware_name[0]` (`firmware_name`) and `qcadev->firmware_name[1]`
(`rampatch_name`, `lines 257-277, 1924-1925`). Because
`sm8250-oppo-cph2207.dts` sets no `firmware-name` property on the
`qcom,qca6390-bt` node, both pointers are `NULL` when `qca_uart_setup()` is
called (`lines 2038-2039`).

In `drivers/bluetooth/btqca.h:51-52`:

```c
#define get_soc_ver(soc_id, rom_ver)	\
	((le32_to_cpu(soc_id) << 16) | (le16_to_cpu(rom_ver)))
```

In `drivers/bluetooth/btqca.c:763-777`, `qca_uart_setup()` computes `rom_ver`
from the low 16 bits of `soc_ver` (i.e., `le16_to_cpu(ver.rom_ver)`).
`QCA_QCA6390` takes the `else` branch (not `QCA_WCN3988` or `QCA_WCN3998`):

```c
soc_ver = get_soc_ver(ver.soc_id, ver.rom_ver);
...
rom_ver = ((soc_ver & 0x00000f00) >> 0x04) | (soc_ver & 0x0000000f);
```

In the `QCA_QCA6390` switch cases of `qca_uart_setup()`:

- Rampatch (`drivers/bluetooth/btqca.c:792-795`):
  ```c
  case QCA_QCA6390:
      snprintf(config.fwname, sizeof(config.fwname),
               "qca/htbtfw%02x.tlv", rom_ver);
      break;
  ```
- NVM (`drivers/bluetooth/btqca.c:885-888`):
  ```c
  case QCA_QCA6390:
      snprintf(config.fwname, sizeof(config.fwname),
               "qca/htnv%02x.bin", rom_ver);
      break;
  ```
  (`QCA_QCA6390` does not call `qca_read_fw_board_id()` or
  `qca_get_nvm_name_by_board()`, so no board-ID suffix is appended.)

Expected `rom_ver` for QCA6390:

- Expected `le16_to_cpu(ver.rom_ver)` is `0x0200` (ROM 2.0, matching
  `rom_build=0x0200` in the `htbtfw20.tlv` patch header above):
  `((0x0200 & 0x00000f00) >> 4) | (0x0200 & 0x0000000f) = 0x20`.
- With `rom_ver = 0x20`, the driver requests `qca/htbtfw20.tlv` and
  `qca/htnv20.bin`.
- **Not yet measured on unit `mb014`**: the controller's actual `ver.soc_id`
  and `ver.rom_ver` cannot be read until a kernel + DTB with `7afdfc354eee`
  (`uart6` + `qcom,qca6390-bt`) is booted. If the controller reports a
  different `ver.rom_ver`, the `%02x` filenames will change accordingly.

## Root Install Commands (Not Executed)

Run as `root` on `cph2207`:

```sh
# 1. Verify staged artifacts match recorded SHA-256 before installing
sha256sum -c <<'EOF'
3fbe07f93d170b1483c1c7f71bdfd6c98862281bfc10898b8cd537b700f688ec  /var/tmp/mb014-fw/qca/htbtfw20.tlv
a4c0cbafc102998805679a2947aa82dd3b0abf1a1c0b372f1630b8ea327e2e8a  /var/tmp/mb014-fw/qca/htnv20.bin
be1d24dd87fd6cd1b45431cd517bf103fffec026aee42fbeab3533633b546ac4  /home/user/.openclaw/workspace/bluez_5.82-1.1_arm64.deb
EOF

# 2. Install QCA6390 Bluetooth firmware with 0644 root:root
install -d -m 0755 -o root -g root /lib/firmware/qca
install -m 0644 -o root -g root /var/tmp/mb014-fw/qca/htbtfw20.tlv /lib/firmware/qca/htbtfw20.tlv
install -m 0644 -o root -g root /var/tmp/mb014-fw/qca/htnv20.bin /lib/firmware/qca/htnv20.bin

# 3. Verify installed firmware
ls -la /lib/firmware/qca/
sha256sum -c <<'EOF'
3fbe07f93d170b1483c1c7f71bdfd6c98862281bfc10898b8cd537b700f688ec  /lib/firmware/qca/htbtfw20.tlv
a4c0cbafc102998805679a2947aa82dd3b0abf1a1c0b372f1630b8ea327e2e8a  /lib/firmware/qca/htnv20.bin
EOF

# 4. Install bluez via dpkg (registers bluetooth.service, D-Bus policy, and udev rules)
dpkg -i /home/user/.openclaw/workspace/bluez_5.82-1.1_arm64.deb
systemctl enable --now bluetooth.service
dpkg -s bluez | grep -E '^(Package|Status|Version|Architecture):'
```

## Post-Boot Verification Commands for `hci0`

Prerequisite (host/owner-gated, with approved recovery path): build and
`fastboot boot` a kernel image, modules (`btqca`, `hci_uart`), and
`sm8250-oppo-cph2207.dtb` from `mb014-bringup` (including `7afdfc354eee`),
with matching modules installed under `/lib/modules/<new-release>/`.

Unprivileged checks (work with `kernel.dmesg_restrict=1`):

```sh
uname -r
ls -la /sys/devices/platform/soc@0/9c0000.geniqup/998000.serial/
ls -la /sys/bus/serial/devices/ /sys/class/bluetooth/ /sys/class/rfkill/
for r in /sys/class/rfkill/*; do
    echo "$(basename "$r"): name=$(cat "$r/name") type=$(cat "$r/type") state=$(cat "$r/state")"
done
systemctl is-active bluetooth.service
bluetoothctl --version
bluetoothctl list
bluetoothctl show
btmgmt info
hciconfig -a
```

Root-only supplemental checks (confirm exact `ver.soc_id`, `ver.rom_ver`, and
firmware download lines):

```sh
journalctl -k -b --no-pager | grep -iE 'qca|hci0|bluetooth|998000|serdev'
journalctl -u bluetooth.service -b --no-pager
```

Active controller smoke test (only after confirming `hci0` exists and rfkill
state is `1` / unblocked):

```sh
bluetoothctl power on
bluetoothctl --timeout 10 scan on
```

## Remaining Gates

- **Root-gated**: copying firmware into `/lib/firmware/qca/`, installing
  `bluez_5.82-1.1_arm64.deb` (and enabling `bluetooth.service`), installing
  matching kernel modules under `/lib/modules/<new-release>/`, and reading
  `journalctl -k`.
- **Host / owner-gated (recovery path required)**: building and
  `fastboot boot`ing the `mb014-bringup` kernel + DTB carrying `7afdfc354eee`.
- **Unmeasured on hardware**: live QCA6390 `ver.soc_id` / `ver.rom_ver`,
  `hci0` registration, rfkill toggling, and BT scan/pairing.
