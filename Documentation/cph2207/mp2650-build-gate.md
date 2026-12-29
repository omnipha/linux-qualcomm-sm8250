# CPH2207 Battery Stack Build Gate and Static Audit (Issue #25)

- **Date:** 2026-12-21
- **Branch / HEAD built:** `mb014-bringup` at `ebc1c32c6ee5`
- **Battery-stack commits audited:**
  - `2f93d0bc5399` (`drivers/power/supply/mp2650.c`, replaces `mp2650_telemetry.c`; `CONFIG_CHARGER_MP2650=m`)
  - `fdbe92bf6c2a` (`Documentation/devicetree/bindings/power/supply/mps,mp2650.yaml`, `battery` `simple-battery` node, `power-supplies = <&fuel_gauge>` on `charger@5c`)
  - `fuel_gauge@55` (`ti,bq28z610` on `i2c16`, `CONFIG_BATTERY_BQ27XXX_I2C=y`)
- **Host toolchain:** Debian clang `19.1.7 (3+b1)` (`LLVM=1`), unprivileged (`uid=10000`), out-of-tree `/tmp/cph2207-mp2650-build` (worktree clean during build)

## Build Gate Results

### Commands and exit statuses

```sh
make O=/tmp/cph2207-mp2650-build ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig
# exit 0

make O=/tmp/cph2207-mp2650-build ARCH=arm64 LLVM=1 W=1 -j8 \
    Image Image.gz modules qcom/sm8250-oppo-cph2207.dtb
# exit 0 (full log: /tmp/cph2207-mp2650-build.log)
```

> **Build-path note (issue `#30`):** Historical `O=/tmp/cph2207-mp2650-build` invocations above are kept verbatim. On `mb014`, `/tmp` is RAM-backed `tmpfs` (`5.6G` on a swapless `11.4 GiB` board); do not reuse `O=/tmp/...` — use a disk-backed directory such as `O=/var/tmp/mb014-build/...`. See [tmpfs-oom-guard.md](tmpfs-oom-guard.md).

- **Kernel release:** `7.3.9-gebc1c32c6ee5`
- **Key `.config` options verified:**
  - `CONFIG_EFI_ZBOOT=y`
  - `CONFIG_BATTERY_BQ27XXX=y`
  - `CONFIG_BATTERY_BQ27XXX_I2C=y`
  - `# CONFIG_BATTERY_BQ27XXX_DT_UPDATES_NVM is not set`
  - `CONFIG_CHARGER_MP2650=m`
  - `CONFIG_MODULES=y`
  - `CONFIG_DRIVER_DEFERRED_PROBE_TIMEOUT=10`

### Artifacts

| Artifact | Size (bytes) | SHA-256 |
|---|---:|---|
| `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb` | `123519` | `459c65dededcb85e02eab596e6ef76b4fe34d3a3e57b5fd7d62c6be07426c670` |
| `drivers/power/supply/mp2650.ko` | `377744` | `423b3ad1fadedd2ec78c0bdb075fd78913a073dbc1843152a79af553047d25d6` |
| `arch/arm64/boot/Image.gz` | `13362936` | `2ab70ee146263efa6a24fbd23ebac70302e674836a086e3bbcac8df51e6a8555` |
| `arch/arm64/boot/Image` | `40530432` | (not hashed; target built cleanly) |

### Warnings (`W=1`) and static checks

- **`drivers/power/supply/mp2650.c`:** `0` warnings, `0` errors (`mp2650.o`, `mp2650.mod.o`, `mp2650.ko` built cleanly).
- **`drivers/power/supply/bq27xxx_battery.c` / `bq27xxx_battery_i2c.c`:** `0` warnings, `0` errors.
- **`arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`:** `0` new warnings (only the `2` pre-existing `avoid_unnecessary_addr_size` warnings in `sm8250.dtsi:4979` and `pm8150b.dtsi:205`).
- **`Documentation/devicetree/bindings/power/supply/mps,mp2650.yaml`:** `0` warnings from build (`dt-doc-validate` / Python `dtschema` is not installed on this host, so `dt_binding_check` / `dtbs_check` schema validation could not be run).
- **New-warning count across `mp2650.c`, `mps,mp2650.yaml`, and `sm8250-oppo-cph2207.dts`:** `0`. (Other pre-existing `drivers/power/supply/` `W=1` warnings were in unrelated `qcom_fg.c` and `bq25970_charger.c`; total `warning:` lines across the full kernel build log: `1107`.)
- **`scripts/checkpatch.pl --no-tree -f`:** exit `0`, `0 errors, 0 warnings` on:
  - `drivers/power/supply/mp2650.c` (`579` lines)
  - `Documentation/devicetree/bindings/power/supply/mps,mp2650.yaml` (`53` lines)
  - `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` (`846` lines pre-edit; `850` lines post-edit, `0 errors, 0 warnings`; rebuilt DTB SHA-256 unchanged: `459c65dededcb85e02eab596e6ef76b4fe34d3a3e57b5fd7d62c6be07426c670`)

## Static Audit of `drivers/power/supply/mp2650.c`

No defect provable from source was found in `mp2650.c`; no driver code was changed.

### 1. Zero I2C register writes on probe — CONFIRMED

- The only write call anywhere in `drivers/power/supply/mp2650.c` is `i2c_smbus_write_byte_data(mp->client, reg, new)` inside `mp2650_update_bits()` (`drivers/power/supply/mp2650.c:118`).
- `mp2650_probe()` (`drivers/power/supply/mp2650.c:500-553`) issues only three single-byte reads via `mp2650_read_byte()` (`i2c_smbus_read_byte_data`, line `92`):
  - `MP2650_REG_STATUS` (`0x13`) at line `524`
  - `MP2650_REG_REV` (`0x15`) at line `529`
  - `MP2650_REG_CELL_CFG` (`0x07`) at line `534`
- `mp2650_probe()` never calls `mp2650_update_bits()` or any `mp2650_set_*()` helper.
- `mp2650_desc` (`drivers/power/supply/mp2650.c:478-486`) defines no `.init` callback, and `devm_power_supply_register()` (line `544`) never invokes `set_property` (`power_supply_core.c:1455-1456` rejects `power_supply_set_property()` with `-ENODEV` while `psy->use_cnt <= 0`, until line `1833`).

### 2. Userspace-reachable register write paths and clamp bounds — ALL CLAMPED

- All nine driver-private sysfs attributes in `mp2650_attrs[]` (`drivers/power/supply/mp2650.c:425-476`) use `DEVICE_ATTR_RO`: `vbat_uv`, `vsys_uv`, `ichg_ua`, `vin_uv`, `iin_ua`, `psys_uw`, `idsg_ua`, `status_reg`, `rev_reg`. None is writable.
- `power_supply_attr_is_visible()` (`drivers/power/supply/power_supply_sysfs.c:482-484`) grants `S_IWUSR` only when `power_supply_property_is_writeable() > 0`, and `power_supply_store_property()` (line `458`) forwards writes to `mp2650_set_property()` (`drivers/power/supply/mp2650.c:394-410`).
- `mp2650_property_is_writeable()` (`drivers/power/supply/mp2650.c:412-423`) returns `1` for exactly three properties and `0` for all others; `mp2650_set_property()` returns `-EINVAL` for all others.

| `power_supply` property | Setter (`mp2650.c`) | Register / mask | Encoded datasheet range & step | Code clamp & encoded register values | Preserved bits / concurrency |
|---|---|---|---|---|---|
| `INPUT_CURRENT_LIMIT` | `mp2650_set_iin_lim` (`222-236`) | `REG00h` (`0x00`), `GENMASK(6, 0)` (`30-34`) | `0..5000000` uA, `50000` uA/LSB | `clamp(val_ua, 0, 5000000)`, `code = clamped / 50000` → `0..100` (`0x00..0x64`) | Bit 7 preserved; `mp->lock` mutex (`106`); no-op write skipped (`113-116`) |
| `CONSTANT_CHARGE_CURRENT` | `mp2650_set_ichg` (`251-263`) | `REG02h` (`0x02`), `GENMASK(6, 0)` (`39-43`) | `0..5000000` uA, `50000` uA/LSB | `clamp(val_ua, 0, 5000000)`, `code = clamped / 50000` → `0..100` (`0x00..0x64`) | Bit 7 preserved; `mp->lock` mutex (`106`); no-op write skipped (`113-116`) |
| `CONSTANT_CHARGE_VOLTAGE` | `mp2650_set_vbatt_reg` (`281-298`) | `REG04h` (`0x04`), `GENMASK(6, 1)` (`53-57`) | `3712500..4500000` uV/cell × `mp->cells`, `12500` uV/cell/LSB | `clamp(val_uv, min_uv, max_uv) / mp->cells`, `code = (per_cell - 3712500) / 12500` → `0..63` (`0x00..0x3f`, shifted left 1 → `0x00..0x7e`) | Bits 7 and 0 (`VRECH_OS`) preserved; `mp->lock` mutex (`106`); no-op write skipped (`113-116`) |

- `mp2650_decode_cells()` (`drivers/power/supply/mp2650.c:488-498`) restricts `mp->cells` to `{2, 3, 4}` (max `4 * 4500000 = 18000000`, fits signed `int`). Negative inputs are clamped to `0` or `min_uv` before division.
- **Result:** No path can write outside the datasheet range encoded in `mp2650.c`. (Incidental core note: `power_supply_store_property()` at `drivers/power/supply/power_supply_sysfs.c:449-456` parses with `kstrtol()` and narrows `long` to `int` via `ssize_t ret` and `value.intval`; out-of-range 64-bit input could wrap before reaching `mp2650_set_*()`, but `mp2650_set_*()` still clamps the wrapped `int` into the encoded range.)

### 3. `power_supply_check_supplies()` deferral and `waiting_for_supplier`

- **Can probe defer forever if `fuel_gauge` (`fuel-gauge@55`) never binds? YES.**
  - **`power_supply_check_supplies()` path:** `mp2650_probe()` passes `cfg.fwnode = dev_fwnode(&client->dev)` (`drivers/power/supply/mp2650.c:542-544`). `__power_supply_register()` assigns `dev->fwnode` (`drivers/power/supply/power_supply_core.c:1757`) and calls `power_supply_check_supplies()` (`power_supply_core.c:1772`, `290-330`). It enumerates `"power-supplies"` via `fwnode_find_reference()` (`power_supply_core.c:300`) and calls `power_supply_find_supply_from_fwnode()` (`power_supply_core.c:309`, `271-288`), which returns `-EPROBE_DEFER` unconditionally (`line 287`) when no registered `power_supply` matches `epsy->dev.fwnode == fwnode`. It does not call `driver_deferred_probe_check_state()`, so `CONFIG_DRIVER_DEFERRED_PROBE_TIMEOUT=10` never relaxes it.
  - **`fw_devlink` path (default `FW_DEVLINK_FLAGS_RPM`, `drivers/base/core.c:1727`):** `power-supplies` is registered as a mandatory supplier binding (`drivers/of/property.c:1416`, `1568`; neither `.optional` nor `.fwlink_flags` is set). `really_probe()` calls `device_links_check_suppliers()` (`drivers/base/dd.c:669-671`) before `mp2650_probe()` runs:
    - If `fuel-gauge@55` never gets a `struct device` (e.g., `&i2c16` fails to probe), `fw_devlink_create_devlink()` returns `-EAGAIN` (`drivers/base/core.c:2245-2263`), leaving the `fwnode_link` in place (`drivers/base/core.c:2369-2373`). `fwnode_links_check_suppliers()` remains non-NULL and `device_links_check_suppliers()` returns `-EPROBE_DEFER` (`drivers/base/core.c:1139-1147`); `fw_devlink_drivers_done()` (`drivers/base/core.c:1829-1846`) iterates only `devlink_class` (`device_link`s), not `fwnode_link`s.
    - If `fuel-gauge@55` gets a `struct device` but `bq27xxx-battery` never binds, `fw_devlink_create_devlink()` creates a managed `device_link` (`drivers/base/core.c:2243`; `DL_FLAG_MANAGED` added at line `827`). Because `CONFIG_BATTERY_BQ27XXX_I2C=y` is built-in and matches `compatible = "ti,bq28z610"` (`drivers/power/supply/bq27xxx_battery_i2c.c:293`), `__driver_probe_device()` calls `dev_set_can_match(dev)` (`drivers/base/dd.c:828`, `857`). When `CONFIG_DRIVER_DEFERRED_PROBE_TIMEOUT=10` expires (`drivers/base/dd.c:261`, `302-318`), `fw_devlink_no_driver()` (`drivers/base/core.c:1829-1837`) skips relaxing the link because `dev_can_match(link->supplier)` is `true`. `charger@5c` stays deferred with `"supplier ... not ready"` (`drivers/base/core.c:1151-1169`). Even with `fw_devlink=permissive` or `fw_devlink=off`, `mp2650_probe()` still defers indefinitely inside `power_supply_check_supplies()`.
  - When `bq27xxx-battery` does bind, `bq27xxx_battery_setup()` sets `.fwnode = dev_fwnode(di->dev)` (`drivers/power/supply/bq27xxx_battery.c:2232`, registered at line `2264`), which satisfies both `fw_devlink` (`device_links_driver_bound()` + `driver_deferred_probe_trigger()`, `drivers/base/dd.c:458`, `467`) and `power_supply_check_supplies()`.
- **What does `waiting_for_supplier` read?**
  - The attribute is created only when `fw_devlink_flags && !fw_devlink_is_permissive() && dev->fwnode` (`drivers/base/core.c:2998-2999`) and removed in `device_links_driver_bound()` (`drivers/base/core.c:1397`) or `device_remove_attrs()` (`drivers/base/core.c:3048`).
  - `waiting_for_supplier_show()` (`drivers/base/core.c:1314-1326`) evaluates `!!fwnode_links_check_suppliers(dev->fwnode)` — it inspects **only** unresolved `fwnode_link`s, not `device_link`s and not `power_supply_check_supplies()`.
  - With default `fw_devlink=rpm`:
    - `fuel-gauge@55` has **no `struct device` yet**: `fwnode_link` remains → `waiting_for_supplier` reads **`1`**.
    - `fuel-gauge@55` **has a `struct device`** (even if `bq27xxx-battery` never binds): `__fw_devlink_link_to_consumers()` (`drivers/base/core.c:2328-2331`) or `__fw_devlink_link_to_suppliers()` (`drivers/base/core.c:2369-2373`) deleted the `fwnode_link` after creating the `device_link` → `waiting_for_supplier` reads **`0`**, even while `charger@5c` stays deferred indefinitely (`"supplier ... not ready"`).
  - With `fw_devlink=permissive` or `fw_devlink=off`: the `waiting_for_supplier` file is not created (`drivers/base/core.c:2998`).

### 4. `REG14h` (latched, clear-on-read) is never read — CONFIRMED

- No register macro is defined for `0x14` in `drivers/power/supply/mp2650.c`; `REG14h` appears only in comments (`lines 13, 73`) and the `dev_info()` string (`line 550`).
- Adjacent registers `MP2650_REG_STATUS` (`0x13`, line `65`) and `MP2650_REG_REV` (`0x15`, line `74`) are read exclusively via `mp2650_read_byte()` (`i2c_smbus_read_byte_data`, line `92`) — lines `142`, `168`, `190`, `338`, `461`, `524` (`0x13`) and lines `462`, `529` (`0x15`).
- The lowest word read (`mp2650_read_adc()` / `i2c_smbus_read_word_data`, line `128`) is `MP2650_REG_VBAT_ADC` (`0x16`, line `75`, covering `0x16..0x17`); no multi-byte read spans `0x14`.

## Header Cleanup

- Replaced the stale `"USB-only bring-up"` / `"Experimental: never booted on this device"` comment in `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` lines `3-9` with an accurate scope statement referencing `Documentation/cph2207/STATUS.md`, keeping the DTB 12 / DTBO 26 provenance note (issues `#8` and `#9`) and the warning that neither the upstream MTP board nor the OnePlus tree describes this OPPO board. Comment-only; no node or property altered.

## Not Measured on Device

This work is strictly host-only (`uid=10000`, no root, no fastboot host, no flashing, no boot, no reboot, no module load, no `/lib/firmware` writes, no UI or USB gadget changes).

- The running kernel on hardware (`7.3.9-g626df16b475b`) predates `2f93d0bc5399` and `fdbe92bf6c2a`.
- `mp2650.ko` (replacing `mp2650_telemetry`), `mp2650-charger` `power_supply` registration, `power-supplies = <&fuel_gauge>` pairing/deferral, `waiting_for_supplier`, `bq28z610-0` + `simple-battery` design properties, and writable property clamping were **not** exercised on hardware.
- No charging thresholds, current/voltage limits, or termination behavior were changed or tested.
- `dt-doc-validate` / `dtschema` validation of `mps,mp2650.yaml` was **not** run (tooling unavailable on host).
- All device-measurement checkboxes on issue `#25` remain unticked.
