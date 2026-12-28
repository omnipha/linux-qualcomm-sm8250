# CPH2207 Battery & Charging Acceptance Paths Runbook (`#25`)

Measured on `CPH2207EEA` (`OP4F0BL1`, OPPO Find X3 Neo, SM8250, unit `mb014`),
running kernel `7.3.9-g626df16b475b` (`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026 aarch64`),
repo branch `mb014-bringup` at `e73e0e87a334` (after `ed736a2a6b2b`; 12
first-parent commits / 16 total commits of kernel/DT/doc work ahead of
`626df16b475b`), measured `2026-12-28T01:13Z-01:16Z`.

Scope: **unprivileged documentation and verification only**.
`/usr/libexec/deck` was not modified, `omnipha-ui.service` was not restarted,
`/usr/local/sbin/omnipha-ui-start.sh` (`deck --unlocked`) was not touched, no
USB/NCM gadget settings were changed, no reboot or flashing was performed, and
no command depended on `dmesg` (`kernel.dmesg_restrict=1`).

## Acceptance Name Mapping

The issue `#25` acceptance text names generic paths
`/sys/class/power_supply/battery` and `/sys/class/power_supply/usb`. Neither
symlink exists on this unit (`No such file or directory`). Instead, three real
`power_supply` nodes are present:

| Issue-25 Name | Exists? | Real Node(s) on `mb014` | `type` | Role |
|---|---|---|---|---|
| `/sys/class/power_supply/battery` | No | `/sys/class/power_supply/bq28z610-0` | `Battery` | TI BQ28Z610 external 2S pack fuel gauge (`i2c-16@0x55`) |
| `/sys/class/power_supply/usb` | No | `/sys/class/power_supply/mp2650-charger` | `USB` | Primary 2S charger IC (`i2c-5@0x5c`, running `mp2650_telemetry` on `7.3.9-g626df16b475b`) |
| `/sys/class/power_supply/usb` | No | `/sys/class/power_supply/pm8150b-charger` | `USB` | PM8150B USB-in monitor-only (`qcom,monitor-only`, `charging_enabled=0`) |

### Which Node Carries `online`, `status`, `voltage_now`, and `capacity`

| Property | `bq28z610-0` | `mp2650-charger` | `pm8150b-charger` | Meaning / Caveat |
|---|---|---|---|---|
| `online` | absent | **`1`** | **`1`** | USB input presence: check `mp2650-charger` (primary charger `VIN_PG`) and `pm8150b-charger` (PMIC monitor) |
| `status` | **`Not charging`** | **`Full`** | **`Not charging`** | `bq28z610-0` reflects pack flow (`current_now=0`); `mp2650-charger` reflects charger IC state (`status_reg=0x0f`, charge termination); `pm8150b-charger` is monitor-only (`charging_enabled=0`) |
| `voltage_now` | **`8562000`** uV | **`4875000`** uV | **`4996192`** uV | Different rails: 2S pack voltage (`bq28z610-0`), USB-C `V_IN` ADC (`mp2650-charger`), PM8150B USB-in (`pm8150b-charger`) |
| `capacity` | **`100`** (%) | absent | absent | Only `bq28z610-0` reports state-of-charge percentage |

Note: on `mp2650_telemetry` (running kernel), `pm8150b-charger` reports
`current_now=0` uA even when drawing power because USB-C input current enters
through `mp2650@0x5c` (`mp2650-charger/current_now=375000` uA in this snapshot),
not PM8150B's charging path.

## Live Sysfs Snapshot (`2026-12-28T01:15:45+00:00`)

Read directly from `/sys/class/power_supply/*` on `7.3.9-g626df16b475b`:

### `/sys/class/power_supply/bq28z610-0`

Real path: `/sys/devices/platform/soc@0/8c0000.geniqup/888000.i2c/i2c-16/16-0055/power_supply/bq28z610-0`

| Attribute | Live Value |
|---|---|
| `type` | `Battery` |
| `manufacturer` | `Texas Instruments` |
| `present` | `1` |
| `status` | `Not charging` |
| `health` | `Good` |
| `technology` | `Li-ion` |
| `capacity` | `100` |
| `capacity_level` | `Normal` |
| `voltage_now` | `8562000` |
| `current_now` | `0` |
| `power_avg` | `0` |
| `charge_full_design` | `2225000` |
| `charge_full` | `1347000` |
| `charge_now` | `1344000` |
| `cycle_count` | `846` |
| `temp` | `243` |
| `time_to_empty_now` | `No data available` |
| `time_to_full_now` | `No data available` |

### `/sys/class/power_supply/mp2650-charger`

Real path: `/sys/devices/platform/soc@0/9c0000.geniqup/994000.i2c/i2c-5/5-005c/power_supply/mp2650-charger`

| Attribute | Live Value |
|---|---|
| `type` | `USB` |
| `manufacturer` | `Monolithic Power Systems` |
| `model_name` | `MP2650` |
| `online` | `1` |
| `status` | `Full` |
| `voltage_now` | `4875000` |
| `constant_charge_voltage` | `8550000` |
| `current_now` | `375000` |
| `constant_charge_current` | `0` |
| `power_now` | `1875000` |

Supplemental read-only I2C telemetry attributes on
`/sys/bus/i2c/devices/5-005c/` (`DRIVER=mp2650-telemetry`, read
`2026-12-28T01:14Z`): `vbat_uv=8550000`, `vsys_uv=8625000`, `ichg_ua=0`,
`vin_uv=4925000`, `iin_ua=443750`, `psys_uw=2000000`, `idsg_ua=25000`,
`status_reg=0x0f`, `rev_reg=0x1d`.

### `/sys/class/power_supply/pm8150b-charger`

Real path: `/sys/devices/platform/soc@0/c440000.spmi/spmi-0/0-02/c440000.spmi:pmic@2:charger@1000/power_supply/pm8150b-charger`

| Attribute | Live Value |
|---|---|
| `type` | `USB` |
| `manufacturer` | `Qualcomm` |
| `model_name` | `c440000.spmi:pmic@2:charger@1000` |
| `online` | `1` |
| `status` | `Not charging` |
| `health` | `Good` |
| `voltage_now` | `4996192` |
| `voltage_max` | `4370000` |
| `current_now` | `0` |
| `current_max` | `1600000` |
| `input_current_limit` | `1600000` |
| `usb_type` | `Unknown SDP [DCP] CDP C PD PD_PPS` |
| `charging_enabled` | `0` |
| `float_voltage_cfg` | `0x4d (4370000 uV)` |

Note: on `mb014-bringup`, commit `2f93d0bc5399` replaces `mp2650_telemetry.c`
with the full `mp2650.c` driver (`CONFIG_CHARGER_MP2650=m`, retaining the
9 read-only `5-005c` telemetry attributes and exposing additional properties
such as `INPUT_CURRENT_LIMIT`, `INPUT_VOLTAGE_LIMIT`, and `CHARGE_TYPE`), and
commit `fdbe92bf6c2a` adds the `simple-battery` node and one-way
`power-supplies = <&fuel_gauge>` pairing. Both remain **build-tested only**
until the HEAD kernel + DTB are booted on device.

### Live `upower` and UI State (`2026-12-28T01:13Z`)

- `upower -d` (`daemon-version: 1.90.9`, `on-battery: no`):
  - `battery_bq28z610_0`: `state=fully-charged`, `percentage=100%`,
    `voltage=8.561 V`, `energy=11.506 Wh` / `11.5317 Wh` (design `19.0482 Wh`,
    capacity `60.5393%`), `temperature=24.1 C`, `charge-cycles=846`,
    `icon-name='battery-full-charged-symbolic'`
  - `line_power_mp2650_charger`: `online=yes`, `icon-name='ac-adapter-symbolic'`
  - `line_power_pm8150b_charger`: `online=yes`, `icon-name='ac-adapter-symbolic'`
  - `DisplayDevice`: `state=fully-charged`, `percentage=100%`,
    `energy-rate=0 W`, `icon-name='battery-full-charged-symbolic'`
- `omnipha-ui.service`: `active (running)` (`Main PID 447`, running
  `/usr/libexec/deck --unlocked` `PID 489`), `/tmp/deck.log` reports
  `Deck ready after 0.33s`.
- `gsettings get org.gnome.desktop.interface show-battery-percentage`: `true`
  (`/usr/local/sbin/omnipha-ui-start.sh` sets `GSETTINGS_BACKEND=memory`, so
  the compiled gschema override supplies this value).

## Audited `deck` Artifact (`SHA-256` Re-confirmed `2026-12-28`)

| Path | Size (bytes) | Mode / Owner | SHA-256 | State |
|---|---:|---|---|---|
| `/var/tmp/deck-build-usr/src/deck` | `10991096` | `0700` `user:user` | `f4152cc4f8c6cec781276053addc48f4d9a93902b8f7f700b011c9ff1fcdb61e` | Staged audited build (awaiting root install) |
| `/usr/libexec/deck` | `10815864` | `0755` `root:root` | `e32420dcb7d12c32d74b5fc7e6007512d9a00579a6c808d2cdb7e7b0b8a8b174` | Installed pre-fix binary (untouched) |

## Root Install Command for Audited `deck` (Not Executed)

Use `install` to a temporary path on the same filesystem followed by `mv -f`
so the running `/usr/libexec/deck` binary is replaced atomically without
hitting `ETXTBSY`. Note the staged binary is mode `0700 user:user`, so
`-m 0755 -o root -g root` is required. Do **not** edit
`/usr/local/sbin/omnipha-ui-start.sh` (`deck --unlocked` keeps the lock screen
removed).

```sh
# 1. Confirm pre-fix installed binary and staged audited artifact
sha256sum -c <<'EOF'
e32420dcb7d12c32d74b5fc7e6007512d9a00579a6c808d2cdb7e7b0b8a8b174  /usr/libexec/deck
f4152cc4f8c6cec781276053addc48f4d9a93902b8f7f700b011c9ff1fcdb61e  /var/tmp/deck-build-usr/src/deck
EOF

# 2. Keep a rollback copy of the pre-fix binary
cp -a /usr/libexec/deck /root/deck.pre-fix.e32420dcb7d1.bak

# 3. Atomically install the audited binary with 0755 root:root
install -m 0755 -o root -g root /var/tmp/deck-build-usr/src/deck /usr/libexec/deck.new
sha256sum -c <<'EOF'
f4152cc4f8c6cec781276053addc48f4d9a93902b8f7f700b011c9ff1fcdb61e  /usr/libexec/deck.new
EOF
mv -f /usr/libexec/deck.new /usr/libexec/deck
```

Rollback (only if `omnipha-ui.service` fails after restart):

```sh
mv -f /root/deck.pre-fix.e32420dcb7d1.bak /usr/libexec/deck
systemctl restart omnipha-ui.service
```

## Post-Install Verification Commands

Run after installing `/usr/libexec/deck`:

```sh
# 1. Confirm installed binary hash and permissions
ls -la /usr/libexec/deck
sha256sum /usr/libexec/deck
# Expected: f4152cc4f8c6cec781276053addc48f4d9a93902b8f7f700b011c9ff1fcdb61e  /usr/libexec/deck

# 2. Restart UI stack and confirm deck --unlocked comes up cleanly
systemctl restart omnipha-ui.service
systemctl status omnipha-ui.service --no-pager
grep -E 'Deck ready|battery|WARNING|ERROR' /tmp/deck.log | tail -n 20

# 3. Check battery quick-setting data source and percentage toggle
gsettings get org.gnome.desktop.interface show-battery-percentage
# Expected: true
upower -d

# 4. Re-read real sysfs power_supply nodes
for d in /sys/class/power_supply/bq28z610-0 /sys/class/power_supply/mp2650-charger /sys/class/power_supply/pm8150b-charger; do
    echo "=== $(basename "$d") ==="
    for a in online status voltage_now current_now capacity usb_type; do
        [ -r "$d/$a" ] && echo "  $a=$(cat "$d/$a")"
    done
done
```

Battery quick-setting state check: after `omnipha-ui.service` restarts, open
the quick settings panel on the physical display (or capture a screenshot as
root/owner) and verify the battery icon, percentage label (`show-battery-percentage=true`),
and charging/fully-charged indicator match `upower -d` `DisplayDevice`.

## Remaining Gates

- **Root-gated**:
  - Backing up `/usr/libexec/deck`, installing `/var/tmp/deck-build-usr/src/deck`
    (`f4152cc4f8c6cec781276053addc48f4d9a93902b8f7f700b011c9ff1fcdb61e`), and
    restarting `omnipha-ui.service`.
  - Installing matching kernel modules when booting the `mb014-bringup` HEAD
    kernel.
- **Host / owner-gated (recovery path required)**:
  - Building and `fastboot boot`ing the `mb014-bringup` HEAD kernel + DTB to
    verify the full `mp2650.c` driver (`2f93d0bc5399`), `simple-battery` node,
    and one-way `power-supplies = <&fuel_gauge>` pairing (`fdbe92bf6c2a`).
- **Owner-measured (physical hardware / visual)**:
  - **Wall-charger swap**: disconnect USB / attach a wall charger and record
    transitions of `mp2650-charger` (`online`, `status`, `voltage_now`,
    `current_now`), `pm8150b-charger` (`online`, `usb_type`, `voltage_now`),
    and `bq28z610-0` (`status`, `current_now`, `capacity`).
  - **Battery quick-setting visual check**: confirm top bar and quick-setting
    battery state on the physical panel, including `PENDING_CHARGE` charging
    icon behavior when plugged in below `100%` (not exercised while the pack
    is at `100%`).
