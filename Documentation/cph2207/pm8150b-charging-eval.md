# PM8150B Reference Charging Patch Evaluation (Issue #14)

- **Date:** 2026-12-21
- **Branch / HEAD evaluated:** `mb014-bringup` at `fdbe92bf6c2a`
- **Historical baseline in issue #14:** `0335ac0868c92a787c5af193aed133082553a60c`
- **Target driver:** `drivers/power/supply/qcom_pm8150b_charger.c` (`SPDX-License-Identifier: GPL-2.0-only`, Teguh Sobirin)
- **CPH2207 DT node:** `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` lines 704–713 (`&pm8150b_charger` sets `qcom,monitor-only;`, no `power-supplies`, no `qcom,fuel-gauge`; `&pm8150b_typec` stays `status = "disabled"` from `pm8150b.dtsi`)
- **Reference repo:** `darknagel/oneplus-instantnoodlep-nura-unofficial` (`kernel-patches/`, fetched to `/tmp` only; not committed)
  - `0230-power-supply-qcom_pm8150b-detect-the-charger-when-US.patch` (ref `922e42ec375097fa555456816c81f477c3d6dabb`, HTTP 200, 3.3 KB)
  - `0231-power-supply-qcom_pm8150b-terminate-on-the-analog-cu.patch` (ref `6d79c5a98a81e013537f0050b28b7171f13987fa`, HTTP 200, 2.7 KB)
- **Driver / DTS / `STATUS.md` changes:** None. Build skipped (no driver or DTS change landed).

## Verdict Table

Classes: `(a)` portable now, `(b)` portable after adaptation, `(c)` not applicable, `(d)` unsafe without device measurement.

| Patch | Ref | Class (`mb014-bringup` / `fdbe92bf6c2a`) | Blocking / classification reason |
|---|---|---|---|
| `0230-power-supply-qcom_pm8150b-detect-the-charger-when-US.patch` | `922e42ec3750` | `(c)` not applicable | All 5 hunks are already semantically implemented in `HEAD` by commit `69e793a2e782` (clean-room adaptation cherry-picked from `985739ddb44e`). Dry-run fails 5/5 hunks due to context/comment/layout drift against `HEAD` (and 5/5 against `0335ac0868c9` because `0085`/`0165` were absent there). On CPH2207, `qcom,monitor-only` exits `smb5_status_change_work()` at line 712 and `power-supplies` is absent (`has_tcpm == false`), so the path is provably inert. |
| `0231-power-supply-qcom_pm8150b-terminate-on-the-analog-cu.patch` | `6d79c5a98a81` | `(c)` not applicable (`(d)` if `qcom,monitor-only` were ever absent without device measurement) | Both hunks are already semantically implemented in `HEAD` by commit `69e793a2e782` (`CHGR_ENG_CHARGING_CFG`/`CHGR_ITERM_USE_ANALOG_BIT` at lines 87–88, written in both `smb5_init_seq[]` lines 1313–1315 and `smb5_probe()` lines 1464–1467). Applying `0231` fails hunk #2 (different `smb5_probe()` structure vs `0166`) and hunk #1 matches at offset `-6` (line 77), which would duplicate the macros. Both write sites are skipped when `qcom,monitor-only` is set (lines 1397 and 1429), so it is provably inert on CPH2207. On any board without `qcom,monitor-only`, modifying charge termination is `(d)` unsafe without device measurement. |

## Dry-Run Reproduction

Against `0335ac0868c9` (copied to `/tmp`):

- `0230`: `patch -p1 --dry-run --batch` failed 5/5 hunks (lines 275, 393, 713, 754, 820).
- `0231`: `patch -p1 --dry-run --batch` applied hunk #1 at line 73 (fuzz 2, offset -10) and failed hunk #2 at line 1629 (1/2 failed).

Against `HEAD` (`fdbe92bf6c2a`):

- `0230`: `git apply --check -p1` failed at line 275; `patch -p1 --dry-run --batch` failed 5/5 hunks (lines 275, 393, 713, 754, 820).
- `0231`: `git apply --check --verbose` and `patch -p1 --dry-run --batch` matched hunk #1 at line 77 (offset -6 — would insert duplicate `#define` lines) and failed hunk #2 at line 1626/1629 (1/2 failed).

## Hunk-by-Hunk Mapping

### Patch `0230` (USB-A / BC1.2 detection when USB-C does not attach)

| Hunk | Ref target (func / line) | Equivalent in `0335ac0868c9` | Equivalent in `HEAD` (`fdbe92bf6c2a`) | Why hunk fails on `HEAD` (and `0335ac0868c9`) |
|---|---|---|---|---|
| #1 | Macro block (`275`): adds `TCPM_OFFLINE_POLLS` (`2`) | None (`CURRENT_MAX_UA` is `DCP_CURRENT_UA` at line 257; no `APSD_MAX_RETRIES`, no `FAST_CHARGE_CURRENT_MAX_UA`) | `#define TCPM_OFFLINE_POLLS 2` at line 273 | Already present; tab alignment, missing comment line above, and `DEFAULT_TERM_CURRENT_UA` line below differ. On `0335ac0868c9`, `0085` macros were absent. |
| #2 | `struct smb5_chip` (`393`): adds `unsigned int offline_polls;` | None (`struct smb5_chip` at line 294 lacks `has_tcpm`, `apsd_started`, `apsd_retries`, `user_current_limit`, `source_current_limit`, `usb_type`) | `unsigned int offline_polls;` at line 350 | Already present; `monitor_only` field exists and `0085` fields differ in line offset. On `0335ac0868c9`, `0085` fields were absent. |
| #3 | `smb5_status_change_work()` (`713`): in `if (chip->has_tcpm)` / `if (!online)`, check `smb5_sink_vbus_present()`, debounce `TCPM_OFFLINE_POLLS`, then `goto legacy;` | None (simple 3-iteration `msleep(100)` APSD loop at lines 483–533; no TCPM supplier flow or `smb5_sink_vbus_present()`) | Lines 718–738 | Already present with equivalent logic; `monitor_only` branch precedes it (lines 686–712) and inline comments differ slightly. On `0335ac0868c9`, `0085` and `0165` were absent. |
| #4 | `smb5_status_change_work()` (`754`): adds `legacy:` label | None | `legacy:` at line 777 | Already present; reference comment `/* Default Rp or a legacy cable... */` is absent in `HEAD`. On `0335ac0868c9`, `legacy:` control flow did not exist. |
| #5 | `smb5_status_change_work()` `fail:` (`820`): adds `chip->offline_polls = 0;` | None | `chip->offline_polls = 0;` at line 830 | Already present; reference comment `/* Keep pSnkStdby... */` is absent in `HEAD`. On `0335ac0868c9`, `fail:` path and `smb5_sink_vbus_present()` did not exist. |

### Patch `0231` (analog current-sense charge termination)

| Hunk | Ref target (func / line) | Equivalent in `0335ac0868c9` | Equivalent in `HEAD` (`fdbe92bf6c2a`) | Why hunk fails (or falsely matches) on `HEAD` (and `0335ac0868c9`) |
|---|---|---|---|---|
| #1 | Macro block (`83`): adds `CHGR_ENG_CHARGING_CFG` (`0xc0`) and `CHGR_ITERM_USE_ANALOG_BIT` (`BIT(3)`) | None | Lines 87–88 (below `FLOAT_VOLTAGE_CEILING_UV`) | Matches falsely at line 77 (offset `-6`) right after `TCCC_CHARGE_CURRENT_TERMINATION_CFG`, because `FLOAT_VOLTAGE_CFG` sits directly below it; applying would **duplicate** both macros. On `0335ac0868c9`, matched with fuzz 2 / offset `-10`. |
| #2 | `smb5_probe()` (`1626`): after writing `TCCC_CHARGE_CURRENT_TERMINATION_CFG` with `POLICY_ITERM_UA`, set `CHGR_ITERM_USE_ANALOG_BIT` in `CHGR_ENG_CHARGING_CFG` before `BARK_BITE_WDOG_PET` | None (`smb5_probe()` at line 842 writes neither `TCCC_CHARGE_CURRENT_TERMINATION_CFG` nor `CHGR_ENG_CHARGING_CFG`) | `smb5_init_seq[]` lines 1313–1315 (via `smb5_init_hw()` line 1398) **and** `smb5_probe()` lines 1464–1467 (using `batt_info->charge_term_current_ua`, fallback `DEFAULT_TERM_CURRENT_UA = 200000`, inside `if (!chip->monitor_only)`) | Already present; `HEAD` does not use the `0166` `if (!rc)` chain with `POLICY_ITERM_UA` or `BARK_BITE_WDOG_PET` in `smb5_probe()`. On `0335ac0868c9`, `0166` probe setup was absent. |

## Prerequisite Analysis (by Function / Struct / Define Presence)

All 10 reference patches (`0068`, `0073`, `0082`–`0087`, `0165`–`0166`) were fetched from ref `6d79c5a98a81e013537f0050b28b7171f13987fa` into `/tmp/ref-patches/` and checked by symbol presence, not filename.

| Ref patch | Key functions / structs / defines / DT nodes | `0335ac0868c9` | `HEAD` (`fdbe92bf6c2a`) | Relevance to `0230` / `0231` |
|---|---|---|---|---|
| `0068` | `FLOAT_VOLTAGE_MIN_UV`, `FLOAT_VOLTAGE_MAX_UV`, `FLOAT_VOLTAGE_STEP_UV`, `(fv_uv - 3600000) / 10000` | Absent (legacy `(v - 3487500) / 7500 + 1` at line 911) | **Present** (lines 82–84, 563, 1435–1445; plus `FLOAT_VOLTAGE_CEILING_UV` at line 85) | Context for `0231` hunk #1 macro placement |
| `0073` | `smb5_get_iio_chan()` gates on `smb5_get_prop_usb_online()` instead of `STATUS == CHARGING` | Absent (checked `STATUS != CHARGING`) | **Present** (lines 1022–1040) | Independent telemetry fix |
| `0082` | `devm_pm_set_wake_irq()` | Absent (`dev_pm_set_wake_irq` at line 934) | **Present** (line 1505) | Independent probe cleanup |
| `0083` | `POWER_SUPPLY_PROP_CURRENT_NOW` scales `smb5_get_iio_chan()` by `* 5` | Absent (unscaled) | **Present** (lines 1105–1108) | Independent telemetry scaling |
| `0084` | `smb5_get_prop_health()` reports `POWER_SUPPLY_HEALTH_OVERVOLTAGE` | Absent (logged `dev_err` only) | **Present** (lines 1055–1058; retains `dev_err`) | Independent health reporting |
| `0085` | `struct mutex lock`, `ready`, `has_tcpm`, `apsd_started`, `apsd_retries`, `user_current_limit`, `source_current_limit`, `usb_type`, `APSD_MAX_RETRIES`, `POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT`, `smb5_set_charge_current()`, `smb5_queue_status_work()`, `smb5_external_power_changed()`, `smb5_supplier_property()`, `smb5_apply_input_limit()`, rewritten `smb5_status_change_work()`, `smb5_stop()`, `smb5_handle_usb_source_change()`, optional `usbin-src-change` IRQ, 0.5/1.5/1.5/3.0 A limits | Absent | **Present** (adapted in `69e793a2e782`: lines 267–272, 345–353, 360, 541, 612–844, 1006–1020, 1225–1232, 1487–1496) | **Required** for `0230` (all 5 hunks) |
| `0086` | `usbin-src-change` IRQ (`<0x2 0x13 0x6 IRQ_TYPE_EDGE_RISING>`) in `pm8150b.dtsi` | Absent | **Present** (`arch/arm64/boot/dts/qcom/pm8150b.dtsi:117,122`) | Runtime trigger for `0085`/`0230` |
| `0087` | `constant-charge-current-max-microamp = <2000000>` and `power-supplies = <&pm8150b_typec>` on `&pm8150b_charger` | Absent | **Present** on `instantnoodlep` (`sm8250-oneplus-instantnoodlep.dts:576,1360`); intentionally **absent** on CPH2207 (`sm8250-oppo-cph2207.dts:704-713`, `qcom,monitor-only;`) | Enables `chip->has_tcpm` for `0230` on `instantnoodlep` only |
| `0165` | `TYPE_C_MISC_STATUS` (`0x50b`), `TYPEC_SNK_SRC_MODE_BIT` (`BIT(6)`), `smb5_sink_vbus_present()`, pSnkStdby fallback on `fail:` | Absent | **Mostly present** (lines 196–197, 386–396, 832–836). Missing the pre-`apply:` `if (current_ua < SDP_CURRENT_UA && smb5_sink_vbus_present(chip))` floor from `0165` hunk #3 (line 802) | **Required** for `0230` hunks #3 and #5 |
| `0166` | `TCCC_CHARGE_CURRENT_TERMINATION_CFG`/`_MASK`, `smb5_temp_zone`/`smb5_zones[]`, `POLICY_FALLBACK_*`, `POLICY_ITERM_UA`, `POLICY_INTERVAL`, `smb5_set_float_voltage()`, `smb5_policy_work()`, `qcom,fuel-gauge`, `BARK_BITE_WDOG_PET` petting, `BATTERY_CHARGER_STATUS_8`/`PRE_TERM_BIT`, `WDOG_POLICY_CFG`, `chip->policy`, `pm_nb`, `smb5_apply_charge_enable()`, `smb5_gauge_read()`, `smb5_suspend()`/`smb5_resume()`/`smb5_shutdown()`/`smb5_pm_ops` | Absent | **Partial** (clean-room variant in `b56552e3c49d`): has `TCCC_CHARGE_CURRENT_TERMINATION_CFG`/`_MASK` (lines 77–78), `smb5_temp_zone`/`smb5_zones[]` (847–868), `POLICY_FALLBACK_*`/`POLICY_HARD_STOP_*`/`POLICY_ITERM_UA`/`POLICY_INTERVAL` (870–875), `smb5_set_float_voltage()` (553), `smb5_policy_work()` (877), `qcom,fuel-gauge` lookup (890), `BARK_BITE_WDOG_PET` in `policy_work` (999). **Absent:** `BATTERY_CHARGER_STATUS_8`/`PRE_TERM_BIT`, `WDOG_POLICY_CFG`, `chip->policy`, `pm_nb`, `smb5_apply_charge_enable()`, `smb5_gauge_read()`, `smb5_suspend()`/`smb5_resume()`/`smb5_shutdown()`/`smb5_pm_ops`, `ZONE_NONE`, `POLICY_SW_FULL_COUNT`/`POLICY_HW_FULL_COUNT`/`POLICY_RECHARGE_COUNT`/`POLICY_OVER_COUNT`/`POLICY_FV_STEP_UV`/`POLICY_OVP_MARGIN_UV`/`POLICY_REST_MARGIN_UV`/`POLICY_HOT_DC`/`POLICY_HYST_DC`, and `SNARL_BARK_BITE_WD_CFG`/`WD_CFG` policy writes in `smb5_probe()`. | Context for `0231` hunk #2 (`smb5_probe()` `if (!rc)` chain with `POLICY_ITERM_UA` and `BARK_BITE_WDOG_PET`) |

## `qcom,monitor-only` Inertness Reasoning

On CPH2207 (`arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts:704-713`), `&pm8150b_charger` sets `qcom,monitor-only;` because the 2S battery is charged by an external MP2650 (`i2c5@0x5c`) with PM8150B `CHARGING_ENABLE_CMD=0` at boot. In `drivers/power/supply/qcom_pm8150b_charger.c`:

- **0230 code path (`smb5_status_change_work()`):** `chip->monitor_only` is checked at line 686 and exits via `goto unlock;` at line 712 after read-only `smb5_get_prop_usb_online()` and `smb5_apsd_get_charger_type()`. It never reaches `if (chip->has_tcpm)` (line 715), `legacy:` (line 777), `apply:` (line 802), `fail:` (line 827), `smb5_apply_input_limit()`, or `CMD_APSD`. In addition, CPH2207 defines no `power-supplies` property on `&pm8150b_charger`, so `chip->has_tcpm` (line 1373) is `false`.
- **0231 code path (`CHGR_ENG_CHARGING_CFG` / `CHGR_ITERM_USE_ANALOG_BIT`):** Both write sites are guarded by `if (!chip->monitor_only)` — `smb5_init_hw()` (line 1397, executing `smb5_init_seq[]` lines 1313–1315) and the probe battery/termination block (line 1429, lines 1464–1467). `smb5_set_property()` returns `-EROFS` (lines 1139–1140), `smb5_property_is_writable()` returns `0` (lines 1179–1180), `smb5_policy_work()` is not scheduled (lines 1521–1524), `wdog-bark` is not requested (line 1499), charging is not enabled (lines 1511–1512), and `smb5_stop()` returns early (line 1015).

Therefore, while `qcom,monitor-only` is set on `&pm8150b_charger`, **both** `0230` and `0231` are provably inert on CPH2207. On any configuration without `qcom,monitor-only`, `0231` changes hardware charge termination and must be treated as `(d)` unsafe without device measurement.

## Incidental Observations (Out of Scope — No Driver Change Made)

- `smb5_handle_wdog_bark()` line 1250 calls `regmap_write(chip->regmap, BARK_BITE_WDOG_PET, BARK_BITE_WDOG_PET_BIT)` without `chip->base +` (compare line 999 in `smb5_policy_work()`). Skipped under `qcom,monitor-only` because `wdog-bark` is not requested (line 1499).
- `HEAD` writes `CHGR_ITERM_USE_ANALOG_BIT` redundantly in both `smb5_init_seq[]` (lines 1313–1315) and `smb5_probe()` (lines 1464–1467), both guarded by `if (!chip->monitor_only)`.
- `0231` hunk #1 applies cleanly at the wrong offset (line 77) on `HEAD` and would silently duplicate `#define CHGR_ENG_CHARGING_CFG` and `#define CHGR_ITERM_USE_ANALOG_BIT`.
- `0165` hunk #3 (minimum `SDP_CURRENT_UA` floor before `apply:` when `smb5_sink_vbus_present(chip)` is true) is not present in `HEAD`; inert under `qcom,monitor-only`.

## Not Measured on Device

This evaluation is host-side and source-only (`uid 10000`, no fastboot host, no flashing, no reboot, no device access). **Nothing in this document was measured on hardware.**

- On CPH2207 (`mb014`): USB-A and USB-C attach/BC1.2 state, negotiated input current limits, battery current, battery voltage, temperature, charge-state transitions, constant-voltage taper, and termination behavior were **not** measured for this evaluation.
- PM8150B hardware registers (`0x1063`, `0x1070`, `0x10c0`, `0x1310`, `0x150b`) were **not** read from CPH2207 in this evaluation.
- Earlier comments on issue #14 report measurements from a different device model (`instantnoodlep`), not CPH2207; those measurements do not apply to CPH2207.
- Because no driver, DTS, or binding file changed, the host build (`omnipha_sm8250_defconfig`, `modules_prepare`, `dtbs`, `W=1`, `checkpatch.pl`) was skipped, and `Documentation/cph2207/STATUS.md` was left unchanged.
- All device-measurement acceptance checkboxes on issue #14 remain unticked.
