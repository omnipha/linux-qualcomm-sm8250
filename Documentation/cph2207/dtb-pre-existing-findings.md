# CPH2207 Pre-existing DTB Schema Findings (Issues #25, #14)

- **Date:** 2026-12-21
- **Branch / base HEAD reproduced:** `mb014-bringup` at `2a371743796b` (`kernel.release`: `7.3.9-g2a371743796b` before edit; `7.3.9-g2a371743796b-dirty` during post-edit verification)
- **Scope:** Host-only DTB schema validation (`uid=10000`, no `sudo`), out-of-tree `/tmp/cph2207-dtb-findings`
- **Tooling (pre-installed, unchanged):** `~/.local/bin/dt-validate` (`dtschema 2026.12`), `yamllint 1.38.0`, `pylibfdt 1.7.2.post2`, `ARCH=arm64 LLVM=1` (Debian clang `19.1.7`)
- **DTS edit:** Renamed `vol-up` / `vol-down` to `key-vol-up` / `key-vol-down` in `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts` (`1` finding fixed: `6 -> 5` total, `3 -> 2` errors; `0` binding schemas edited)

## Result 1 — Reproduction and Enumeration (Pre-Edit)

### Commands and exit codes

```sh
export PATH="$HOME/.local/bin:$PATH"

make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig
# exit 0

make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 CHECK_DTBS=y qcom/sm8250-oppo-cph2207.dtb
# exit 0 (6 findings: 3 error, 3 warning; scripts/Makefile.dtbs:74 runs dt-validate -m ... || true)

dt-validate -s /tmp/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json \
  /tmp/cph2207-dtb-findings/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
# exit 0 (37 output lines, 3 top-level findings: the 3 validation errors only; omits -m unmatched warnings)

dt-validate -m -u Documentation/devicetree/bindings \
  -p /tmp/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json \
  --json-output /tmp/cph2207-dtv-mu.json \
  /tmp/cph2207-dtb-findings/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
# exit 0 (40 output lines, 6 top-level findings: 3 error, 3 warning)
```

> **Build-path note (issue `#30`):** Historical `O=/tmp/cph2207-dtb-findings` invocations above are kept verbatim. For new `mb014` runs, use a disk-backed directory such as `O=/var/tmp/mb014-build/...` instead of RAM-backed `/tmp`. See [tmpfs-oom-guard.md](tmpfs-oom-guard.md).

> Note on exit status: `dtschema 2026.12` (`dtschema.dtb_validate.main()`) returns `None` (`sys.exit(None)` → exit `0`) even when diagnostics are printed, so unmasked `dt-validate` exits `0` independently of `scripts/Makefile.dtbs:74`'s `|| true`. Finding levels below (`error` vs `warning`) and types (`validation` vs `unmatched`) come directly from `--json-output`.

### All 6 findings (exact count matched)

| # | Node path | Level / Type | Producing schema | Message (summary; full text below) | Class | Evidence |
|---|---|---|---|---|---|---|
| 1 | `/soc@0/geniqup@ac0000/i2c@a94000/touchscreen@48` | `warning` / `unmatched` | none (`-m` unmatched) | `failed to match any schema with compatible: ['samsung,s6sy792']` | `binding-gap (resolved)` | `Documentation/devicetree/bindings/input/touchscreen/samsung,s6sy761.yaml:17` accepts only `const: samsung,s6sy761`; `git grep -n s6sy792 Documentation/devicetree/bindings/` has 0 matches. Repo driver `drivers/input/touchscreen/s6sy761.c:882` adds `samsung,s6sy792` without a binding update. DTS node at `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts:481`. Resolved in Result 5. |
| 2 | `/soc@0/spmi@c440000/pmic@2` (`qcom,pm8150b`) | `error` / `validation` | `http://devicetree.org/schemas/mfd/qcom,spmi-pmic.yaml` | `'fuel-gauge@4000' does not match any of the regexes: ...` | `binding-gap (resolved)` | `Documentation/devicetree/bindings/mfd/qcom,spmi-pmic.yaml:135-227` has no `^fuel-gauge@[0-9a-f]+$` entry and sets `additionalProperties: false` at line `250` (unchanged from `v7.3.9` `1dc40cd65935`). Shared `arch/arm64/boot/dts/qcom/pm8150b.dtsi:186-192` adds disabled `pm8150b_fg: fuel-gauge@4000` (in `ccf5257d78a6`, absent in `v7.3.9` `1dc40cd65935`). Also emitted on `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, `sm8250-oneplus-instantnoodlep.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb` in this tree. Resolved in Result 4. |
| 3 | `/soc@0/spmi@c440000/pmic@2` (`qcom,pm8150b`), prop `charger@1000` | `error` / `validation` | `http://devicetree.org/schemas/mfd/qcom,spmi-pmic.yaml` | `charger@1000: 'oneOf' conditional failed, one must be fixed: ...` (full text below) | `binding-gap (resolved)` | `Documentation/devicetree/bindings/mfd/qcom,spmi-pmic.yaml:157-163` validates every enabled `^charger@[0-9a-f]+$` child against `oneOf` of only 4 unrelated schemas: `qcom,pm8916-lbc.yaml:21` (`qcom,pm8916-lbc`), `qcom,pm8941-charger.yaml:15-16` (`qcom,pm8226-charger`, `qcom,pm8941-charger`), `qcom,pm8941-coincell.yaml:22-25` (`qcom,pm8998-coincell`, `qcom,pm8941-coincell`), and `qcom,pmi8998-charger.yaml:15-16` (`qcom,pmi8998-charger`, `qcom,pm660-charger`). None covers `qcom,pm8150b-charger` (`pm8150b.dtsi:109-129`, added in `ccf5257d78a6`, updated in `07e2fa541429`). CPH2207 enables it with `qcom,monitor-only;` (`sm8250-oppo-cph2207.dts:708-717`), a repo-local driver property (`drivers/power/supply/qcom_pm8150b_charger.c:1372`) with no binding. `sm8250-oneplus-instantnoodlep.dtb` emits the same `charger@1000` `oneOf` error (without `qcom,monitor-only`); `sm8250-mtp`/`hdk`/`edo-pdx203` suppress it only because `pm8150b_charger` stays `status = "disabled"`. Resolved in Result 4. |
| 4 | `/soc@0/spmi@c440000/pmic@2/charger@1000` | `warning` / `unmatched` | none (`-m` unmatched) | `failed to match any schema with compatible: ['qcom,pm8150b-charger']` | `binding-gap (resolved)` | `git grep -n pm8150b-charger Documentation/devicetree/bindings/` has 0 matches. Defined in shared `pm8150b.dtsi:109-129` (absent in `v7.3.9` `1dc40cd65935`, added in `ccf5257d78a6`); driver match at `drivers/power/supply/qcom_pm8150b_charger.c:1530`. Also emitted on `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, `sm8250-oneplus-instantnoodlep.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb` in this tree. Resolved in Result 4. |
| 5 | `/soc@0/spmi@c440000/pmic@2/fuel-gauge@4000` | `warning` / `unmatched` | none (`-m` unmatched) | `failed to match any schema with compatible: ['qcom,pm8150b-fg']` | `binding-gap (resolved)` | `git grep -n pm8150b-fg Documentation/devicetree/bindings/` has 0 matches. Defined in shared `pm8150b.dtsi:186-192` (`status = "disabled"`, absent in `v7.3.9` `1dc40cd65935`, added in `ccf5257d78a6`); driver match at `drivers/power/supply/qcom_fg.c:1351`. Also emitted on `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, `sm8250-oneplus-instantnoodlep.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb` in this tree. Resolved in Result 4. |
| 6 | `/gpio-keys` | `error` / `validation` | `http://devicetree.org/schemas/input/gpio-keys.yaml` | `'vol-down', 'vol-up' do not match any of the regexes: '^(button\|event\|key\|switch\|(button\|event\|key\|switch)-[a-z0-9-]+\|[a-z0-9-]+-(button\|event\|key\|switch))$', '^pinctrl-[0-9]+$'` | `dts-mistake` | `Documentation/devicetree/bindings/input/gpio-keys.yaml:26` requires key child node names to start/end with `button`, `event`, `key`, or `switch` (`additionalProperties: false` at line `149`; unchanged from `v7.3.9` `1dc40cd65935`). `sm8250-oppo-cph2207.dts:102,111` used `vol-up`/`vol-down` (matching downstream `sm8250-oneplus-common.dtsi:125,134`). All upstream SM8250 boards use `key-vol-up`/`key-vol-down` (`sm8250-hdk.dts:60`, `sm8250-lenovo-q706f.dts:65`, `sm8250-samsung-common.dtsi:31`, `sm8250-sony-xperia-edo.dtsi:80`, `sm8250-xiaomi-elish-common.dtsi:77`, `sm8250-xiaomi-pipa-common.dtsi:138`). No phandle references them, and `drivers/input/keyboard/gpio_keys.c:809` reads `"label"`, not the node name. |

### Full verbatim `CHECK_DTBS=y` output (pre-edit)

```text
arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: /soc@0/geniqup@ac0000/i2c@a94000/touchscreen@48: failed to match any schema with compatible: ['samsung,s6sy792']
arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: pmic@2 (qcom,pm8150b): 'fuel-gauge@4000' does not match any of the regexes: '(.*)?(wled|leds)@[0-9a-f]+$', '^adc-tm@[0-9a-f]+$', '^adc@[0-9a-f]+$', '^audio-codec@[0-9a-f]+$', '^battery@[0-9a-f]+$', '^charger@[0-9a-f]+$', '^haptics@[0-9a-f]+$', '^led-controller@[0-9a-f]+$', '^mpps@[0-9a-f]+$', '^nvram@[0-9a-f]+$', '^pbs@[0-9a-f]+$', '^pinctrl-[0-9]+$', '^rtc@[0-9a-f]+$', '^temp-alarm@[0-9a-f]+$', '^temperature-sensor@[0-9a-f]+$', '^typec@[0-9a-f]+$', '^usb-detect@[0-9a-f]+$', '^usb-vbus-regulator@[0-9a-f]+$', '^vibrator@[0-9a-f]+$', 'gpio@[0-9a-f]+$', 'phy@[0-9a-f]+$', 'pon@[0-9a-f]+$'
	from schema $id: http://devicetree.org/schemas/mfd/qcom,spmi-pmic.yaml
arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: pmic@2 (qcom,pm8150b): charger@1000: 'oneOf' conditional failed, one must be fixed:
	'io-channel-names', 'io-channels', 'qcom,monitor-only' do not match any of the regexes: '^pinctrl-[0-9]+$'
	'qcom,fast-charge-safe-voltage' is a required property
	'qcom,fast-charge-safe-current' is a required property
	'interrupt-names', 'interrupts', 'io-channel-names', 'io-channels', 'qcom,monitor-only' do not match any of the regexes: '^pinctrl-[0-9]+$'
	'qcom,monitor-only' do not match any of the regexes: '^pinctrl-[0-9]+$'
	'monitored-battery' is a required property
	arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: pmic@2 (qcom,pm8150b): charger@1000:compatible: 'oneOf' conditional failed, one must be fixed:
		['qcom,pm8150b-charger'] is too short
		'qcom,pm8150b-charger' is not one of ['qcom,pm8998-coincell']
		'qcom,pm8941-coincell' was expected
	'qcom,pm8916-lbc' was expected
	'qcom,pm8150b-charger' is not one of ['qcom,pm8226-charger', 'qcom,pm8941-charger']
	'qcom,pm8150b-charger' is not one of ['qcom,pmi8998-charger', 'qcom,pm660-charger']
	['usbin-plugin', 'bat-ov', 'wdog-bark', 'usbin-icl-change', 'usbin-src-change'] is too short
	['usbin-plugin', 'bat-ov', 'wdog-bark', 'usbin-icl-change', 'usbin-src-change'] is too long
	'vbat_det' was expected
	'chg-done' was expected
	'usb-plugin' was expected
	'fast_chg' was expected
	'chg-fast' was expected
	'chg_fail' was expected
	'chg-trkl' was expected
	'chg_done' was expected
	'bat-temp-ok' was expected
	'bat_pres' was expected
	'bat-present' was expected
	[[2, 19, 4, 3], [2, 18, 2, 3], [2, 22, 1, 1], [2, 19, 7, 1], [2, 19, 6, 1]] is too short
	[[2, 19, 4, 3], [2, 18, 2, 3], [2, 22, 1, 1], [2, 19, 7, 1], [2, 19, 6, 1]] is too long
	'usbin_i' was expected
	'usbin_v' was expected
	[[4096]] is too short
	from schema $id: http://devicetree.org/schemas/mfd/qcom,spmi-pmic.yaml
arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: /soc@0/spmi@c440000/pmic@2/charger@1000: failed to match any schema with compatible: ['qcom,pm8150b-charger']
arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: /soc@0/spmi@c440000/pmic@2/fuel-gauge@4000: failed to match any schema with compatible: ['qcom,pm8150b-fg']
arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb: gpio-keys (gpio-keys): 'vol-down', 'vol-up' do not match any of the regexes: '^(button|event|key|switch|(button|event|key|switch)-[a-z0-9-]+|[a-z0-9-]+-(button|event|key|switch))$', '^pinctrl-[0-9]+$'
	from schema $id: http://devicetree.org/schemas/input/gpio-keys.yaml
```

## Result 2 — Cross-check Against Other SM8250 DTBs

```sh
make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 CHECK_DTBS=y \
  qcom/sm8250-mtp.dtb qcom/sm8250-hdk.dtb \
  qcom/sm8250-oneplus-instantnoodlep.dtb qcom/sm8250-sony-xperia-edo-pdx203.dtb
# exit 0
```

> **Build-path note (issue `#30`):** Historical `O=/tmp/cph2207-dtb-findings` path kept verbatim; use `O=/var/tmp/mb014-build/...` for new `mb014` runs. See [tmpfs-oom-guard.md](tmpfs-oom-guard.md).

| DTB | Total findings | Findings matching CPH2207 |
|---|---|---|
| `sm8250-mtp.dtb` | `5` | #2 (`fuel-gauge@4000` regex), #4 (`qcom,pm8150b-charger` unmatched), #5 (`qcom,pm8150b-fg` unmatched) |
| `sm8250-hdk.dtb` | `5` | #2, #4, #5 |
| `sm8250-sony-xperia-edo-pdx203.dtb` | `5` | #2, #4, #5 |
| `sm8250-oneplus-instantnoodlep.dtb` | `56` | #2, #3 (`charger@1000` `oneOf`, with `power-supplies`/`qcom,fuel-gauge` instead of `qcom,monitor-only`), #4, #5, #6 (`vol-down`, `vol-up`) |

Findings #2, #4, and #5 are classified `binding-gap` rather than `upstream-noise` because `pm8150b_charger` and `pm8150b_fg` are absent from upstream `v7.3.9` (`1dc40cd65935`) and were added to shared `arch/arm64/boot/dts/qcom/pm8150b.dtsi` by repo commit `ccf5257d78a6` without corresponding upstream bindings. Finding #3 is likewise `binding-gap` (no binding exists for `qcom,pm8150b-charger` or `qcom,monitor-only`), and #1 is `binding-gap` (no binding exists for `samsung,s6sy792`).

None of the 6 findings is `schema-stale` or `upstream-noise`.

## Result 3 — Minimal DTS Fix and Post-Edit Verification

- **Fixed (`dts-mistake`):** Finding #6 only — in `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts`:
  - `vol-up {` → `key-vol-up {` (line `102`)
  - `vol-down {` → `key-vol-down {` (line `111`)
- **Explicitly not fixed (`binding-gap`):** Findings #1–#5. No binding schema was edited, and no DTS edit was made to silence `samsung,s6sy792`, `pm8150b_charger` (`qcom,pm8150b-charger` / `qcom,monitor-only`), or `pm8150b_fg` (`qcom,pm8150b-fg`). In particular, `qcom,monitor-only` on `&pm8150b_charger` stays untouched (required so PM8150B does not write charger registers on the 2S MP2650 board).

### Post-edit verification commands and exit codes

```sh
make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 CHECK_DTBS=y qcom/sm8250-oppo-cph2207.dtb
# exit 0 (5 findings: #1-#5 unchanged; #6 /gpio-keys gone)

dt-validate -s /tmp/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json \
  /tmp/cph2207-dtb-findings/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
# exit 0 (35 output lines, 2 top-level validation errors: #2 and #3 only)

dt-validate -m -u Documentation/devicetree/bindings \
  -p /tmp/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json \
  --json-output /tmp/cph2207-dtv-mu-after.json \
  /tmp/cph2207-dtb-findings/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
# exit 0 (38 output lines, 5 top-level findings: 2 error, 3 warning)

dt-validate -m -s /tmp/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json \
  -l "mps,mp2650.yaml:bq27xxx.yaml:battery.yaml:qcom,qca6390-bt.yaml:qcom,serial-geni-qcom.yaml:gpio-keys.yaml" \
  /tmp/cph2207-dtb-findings/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
# exit 0 (0 output lines)
```

> **Build-path note (issue `#30`):** Historical `O=/tmp/cph2207-dtb-findings` paths kept verbatim; use `O=/var/tmp/mb014-build/...` for new `mb014` runs. See [tmpfs-oom-guard.md](tmpfs-oom-guard.md).

- **Output DTB:** `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb`, `123527` bytes (`+8` bytes vs `123519` bytes pre-edit, for `key-` on two node names), SHA-256 `2ea832166063be437bab654f50e75554b0634a7ff0f660efaf52ca67afb3d4b6`.
- **Target nodes confirmed present in decompiled DTB with `0` findings:** `charger@5c`, `fuel-gauge@55`, `battery`, `bluetooth`, `serial@998000`, plus `key-vol-up` and `key-vol-down` under `gpio-keys`.

## Device Status (Unchanged / Not Measured)

This work is strictly host-only (`uid=10000`, no `sudo`).

- **Device unchanged / not measured.** No flashing, `fastboot`, boot, reboot, deploy, `modprobe`, `insmod`, or `/lib/firmware` writes were performed.
- USB NCM gadget and on-device UI were untouched.
- No charging threshold, current limit, or voltage limit was changed (`qcom,monitor-only;` preserved on `&pm8150b_charger`).
- Touch stays closed; lock screen stays removed.
- All device-measurement checkboxes on issues `#25` and `#14` stay unticked.

## Result 4 — PM8150B Charger and Fuel-Gauge DT Bindings (Issues #14, #25)

- **Date:** 2026-12-21
- **Branch / base HEAD:** `mb014-bringup` at `a101e0fef5ee`
- **Tooling:** `~/.local/bin/dt-validate` (`dtschema 2026.12`), `yamllint 1.38.0`, `ARCH=arm64 LLVM=1`, `O=/tmp/cph2207-dtb-findings`
- **Scope:** Host-only schema additions; no driver code, DTS content, or `qcom,monitor-only` behavior was changed.

### Schema changes

- Added `Documentation/devicetree/bindings/power/supply/qcom,pm8150b-charger.yaml`:
  - `compatible`: `const: qcom,pm8150b-charger` (`drivers/power/supply/qcom_pm8150b_charger.c:1530`)
  - `reg`: `maxItems: 1` (`qcom_pm8150b_charger.c:1381`)
  - `interrupts` / `interrupt-names` (`minItems: 4`, 5 ordered items matching `pm8150b.dtsi:113-122`): `usbin-plugin` (`:1474`), `bat-ov` (`:1469`), `wdog-bark` (`:1498`), `usbin-icl-change` (`:1479`), and optional `usbin-src-change` (`:1487`, `platform_get_irq_byname_optional`)
  - `io-channels` / `io-channel-names` (ordered per `pm8150b.dtsi:124-126`): `usb_in_i_uv` (`:1391`), `usb_in_v_div_16` (`:1386`)
  - Optional via `$ref: power-supply.yaml#`: `monitored-battery` (`:1430`, `power_supply_get_battery_info`, skipped when `qcom,monitor-only`), `power-supplies` (`:1373`, `device_property_present`)
  - Optional vendor properties: `qcom,monitor-only` (`type: boolean`, `:1372`), `qcom,fuel-gauge` (`phandle`, `:891-892`, `power_supply_get_by_reference`)
  - Required: `compatible`, `reg`, `interrupts`, `interrupt-names`, `io-channels`, `io-channel-names`; `additionalProperties: false`
- Added `Documentation/devicetree/bindings/power/supply/qcom,pm8150b-fg.yaml`:
  - `compatible`: `const: qcom,pm8150b-fg` (`drivers/power/supply/qcom_fg.c:1351`; `qcom,pmi8994-fg` and `qcom,pmi8998-fg` have no DT users in this tree and were not bound here)
  - `reg`: `maxItems: 1` (`qcom_fg.c:1167`, `of_get_address`)
  - `interrupts` / `interrupt-names`: `soc-delta` (`qcom_fg.c:1297`, `of_irq_get_byname`; `mem-avail` at `:1230` applies only to `qcom,pmi8994-fg`)
  - Optional via `$ref: power-supply.yaml#`: `monitored-battery` (`:1222`, `power_supply_get_battery_info`), `power-supplies` (present on `sm8250-xiaomi-pipa-common.dtsi:917`; note `qcom_fg.c:1313` currently calls `power_supply_get_by_name("power-supplies")` rather than reading DT, left unmodified)
  - Required: `compatible`, `reg`, `interrupts`, `interrupt-names`; `additionalProperties: false`
- Extended `Documentation/devicetree/bindings/mfd/qcom,spmi-pmic.yaml`:
  - Added `/schemas/power/supply/qcom,pm8150b-charger.yaml#` to `^charger@[0-9a-f]+$` `oneOf`
  - Added `^fuel-gauge@[0-9a-f]+$` with `oneOf` over `/schemas/power/supply/qcom,pm8150b-fg.yaml#` (no other Qualcomm SPMI PMIC FG binding exists in the tree; `qcom,pm8916-bms-vm.yaml` uses `^battery@[0-9a-f]+$`)
  - Kept `additionalProperties: false` unchanged; no other schema edited.

### Binding checks (all exit `0`)

```sh
yamllint -c Documentation/devicetree/bindings/.yamllint \
  Documentation/devicetree/bindings/power/supply/qcom,pm8150b-charger.yaml \
  Documentation/devicetree/bindings/power/supply/qcom,pm8150b-fg.yaml \
  Documentation/devicetree/bindings/mfd/qcom,spmi-pmic.yaml
# exit 0

make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 dt_binding_check \
  DT_SCHEMA_FILES="power/supply/qcom,pm8150b-charger.yaml"
# exit 0 (CHKDT, LINT, STYLE, DTEX, DTC [C])

make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 dt_binding_check \
  DT_SCHEMA_FILES="power/supply/qcom,pm8150b-fg.yaml"
# exit 0 (CHKDT, LINT, STYLE, DTEX, DTC [C])

make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 dt_binding_check \
  DT_SCHEMA_FILES="mfd/qcom,spmi-pmic.yaml"
# exit 0 (CHKDT, LINT, STYLE, DTEX, DTC [C])
```

> **Build-path note (issue `#30`):** Historical `O=/tmp/cph2207-dtb-findings` paths in Result 4 kept verbatim; use `O=/var/tmp/mb014-build/...` for new `mb014` runs. See [tmpfs-oom-guard.md](tmpfs-oom-guard.md).

### Before / after DTB validation (`dt-validate -m -u`, `--json-output`)

```sh
make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 CHECK_DTBS=y \
  qcom/sm8250-oppo-cph2207.dtb qcom/sm8250-mtp.dtb qcom/sm8250-hdk.dtb \
  qcom/sm8250-oneplus-instantnoodlep.dtb qcom/sm8250-sony-xperia-edo-pdx203.dtb
# exit 0 (before and after)
```

| DTB | Before (`total`: `error` / `warning`) | After (`total`: `error` / `warning`) | Removed findings | Added |
|---|---|---|---|---|
| `sm8250-oppo-cph2207.dtb` | `5` (`2` / `3`) | `1` (`0` / `1`) | #2, #3, #4, #5 | `0` |
| `sm8250-mtp.dtb` | `5` (`3` / `2`) | `2` (`2` / `0`) | #2, #4, #5 | `0` |
| `sm8250-hdk.dtb` | `5` (`3` / `2`) | `2` (`2` / `0`) | #2, #4, #5 | `0` |
| `sm8250-sony-xperia-edo-pdx203.dtb` | `5` (`3` / `2`) | `2` (`2` / `0`) | #2, #4, #5 | `0` |
| `sm8250-oneplus-instantnoodlep.dtb` | `56` (`47` / `9`) | `51` (`44` / `7`) | #2, #3, #4, #5, plus `dt-core.yaml` error on `charger@1000`'s previously unbound `qcom,fuel-gauge` phandle (`b'\x00\x00\x01\x1c'`) | `0` |

- On `sm8250-oppo-cph2207.dtb`, `dt-validate -s` (errors only) exits `0` with `0` output lines; `dt-validate -m -u` reports only finding #1 (`touchscreen@48`: `['samsung,s6sy792']` unmatched warning). Findings #2, #3, #4, and #5 are reclassified `binding-gap (resolved)`.
- On `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb`, only the two pre-existing `fastrpc (shared-dma-pool)` errors remain.
- `grep -n -E 'pm8150b|charger@1000|fuel-gauge@4000|qcom,fuel-gauge|qcom,monitor-only'` on the post-edit `CHECK_DTBS=y` log returns `0` matches across all five DTBs.
- **Device unchanged / not measured.** Host-only validation; no flashing, reboot, or device access performed.

## Result 5 — S6SY792 Touchscreen DT Binding (Issue #24)

- **Date:** 2026-12-21
- **Branch / base HEAD:** `mb014-bringup` at `20f833b8a0c4`
- **Tooling:** `~/.local/bin/dt-validate` (`dtschema 2026.12`), `yamllint 1.38.0`, `ARCH=arm64 LLVM=1`, `O=/tmp/cph2207-dtb-findings`
- **Scope:** Host-only schema update; no driver code, DTS node content, `touchscreen-size-x/y` values, or panel/supply wiring was changed.

### Schema change

- Extended `Documentation/devicetree/bindings/input/touchscreen/samsung,s6sy761.yaml` (rather than adding a separate `samsung,s6sy792.yaml`, because `drivers/input/touchscreen/s6sy761.c` handles both compatibles with the same required properties and all seven in-tree `samsung,s6sy761` DTS/DTSI users remain valid):
  - Updated `title` to `Samsung S6SY761/S6SY792 touchscreen controller`
  - Added `description` noting that on `CPH2207EEA` the S6SY792 firmware reports 5x sub-pixel coordinates (`0..5399` x `0..11999`) despite register `0x23` advertising `1080x2400`, so `touchscreen-size-x/y` of `5400`/`12000` are controller units rather than panel pixels
  - Changed `compatible` from `const: samsung,s6sy761` to `enum: [samsung,s6sy761, samsung,s6sy792]`
  - Added optional `reset-gpios: true` (driver calls `devm_gpiod_get_optional(&client->dev, "reset", GPIOD_OUT_HIGH)` at `drivers/input/touchscreen/s6sy761.c:759`)
  - Kept `required` and `unevaluatedProperties: false` unchanged.

### Binding checks (all exit `0`)

```sh
yamllint -c Documentation/devicetree/bindings/.yamllint \
  Documentation/devicetree/bindings/input/touchscreen/samsung,s6sy761.yaml
# exit 0

make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 dt_binding_check \
  DT_SCHEMA_FILES="input/touchscreen/samsung,s6sy761.yaml"
# exit 0 (SCHEMA, CHKDT, LINT, STYLE, DTEX, DTC [C])
```

> **Build-path note (issue `#30`):** Historical `O=/tmp/cph2207-dtb-findings` paths in Result 5 kept verbatim; use `O=/var/tmp/mb014-build/...` for new `mb014` runs. See [tmpfs-oom-guard.md](tmpfs-oom-guard.md).

### Before / after DTB validation (`dt-validate -m -u`, `--json-output`)

```sh
make O=/tmp/cph2207-dtb-findings ARCH=arm64 LLVM=1 CHECK_DTBS=y \
  qcom/sm8250-oppo-cph2207.dtb qcom/sm8250-mtp.dtb qcom/sm8250-hdk.dtb \
  qcom/sm8250-sony-xperia-edo-pdx203.dtb qcom/sm8250-oneplus-instantnoodlep.dtb
# exit 0 (before and after; pre-edit targets were already up to date in build dir)
```

| DTB | Before (`total`: `error` / `warning`) | After (`total`: `error` / `warning`) | Removed findings | Added |
|---|---|---|---|---|
| `sm8250-oppo-cph2207.dtb` | `1` (`0` / `1`) | `0` (`0` / `0`) | #1 (`samsung,s6sy792` unmatched) | `0` |
| `sm8250-mtp.dtb` | `2` (`2` / `0`) | `2` (`2` / `0`) | none (identical JSON) | `0` |
| `sm8250-hdk.dtb` | `2` (`2` / `0`) | `2` (`2` / `0`) | none (identical JSON) | `0` |
| `sm8250-sony-xperia-edo-pdx203.dtb` | `2` (`2` / `0`) | `2` (`2` / `0`) | none (identical JSON) | `0` |
| `sm8250-oneplus-instantnoodlep.dtb` | `51` (`44` / `7`) | `51` (`44` / `7`) | none (identical JSON) | `0` |

- On `sm8250-oppo-cph2207.dtb`, `dt-validate -s`, `dt-validate -m -u`, and `dt-validate -m -s ... -l samsung,s6sy761.yaml` all exit `0` with `0` findings (`touchscreen-size-x = <5400>`, `touchscreen-size-y = <12000>`, and `reset-gpios` validated cleanly in the compiled DTB). Finding #1 is reclassified `binding-gap (resolved)`.
- Additional `CHECK_DTBS=y` pass covering the remaining in-tree `samsung,s6sy761` users (`qcom/sdm845-samsung-starqltechn.dtb`, `qcom/sm6350-sony-xperia-lena-pdx213.dtb`, `qcom/sm6375-sony-xperia-murray-pdx225.dtb`, `qcom/sm8450-sony-xperia-nagara-pdx223.dtb`, `exynos/exynos8895-dreamlte.dtb`) exited `0` with `0` `s6sy`/`touchscreen` findings.
- **Device unchanged / not measured.** Host-only validation; no flashing, reboot, or device access performed.
