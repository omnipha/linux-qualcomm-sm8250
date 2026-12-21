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

> Note on exit status: `dtschema 2026.12` (`dtschema.dtb_validate.main()`) returns `None` (`sys.exit(None)` → exit `0`) even when diagnostics are printed, so unmasked `dt-validate` exits `0` independently of `scripts/Makefile.dtbs:74`'s `|| true`. Finding levels below (`error` vs `warning`) and types (`validation` vs `unmatched`) come directly from `--json-output`.

### All 6 findings (exact count matched)

| # | Node path | Level / Type | Producing schema | Message (summary; full text below) | Class | Evidence |
|---|---|---|---|---|---|---|
| 1 | `/soc@0/geniqup@ac0000/i2c@a94000/touchscreen@48` | `warning` / `unmatched` | none (`-m` unmatched) | `failed to match any schema with compatible: ['samsung,s6sy792']` | `binding-gap` | `Documentation/devicetree/bindings/input/touchscreen/samsung,s6sy761.yaml:17` accepts only `const: samsung,s6sy761`; `git grep -n s6sy792 Documentation/devicetree/bindings/` has 0 matches. Repo driver `drivers/input/touchscreen/s6sy761.c:882` adds `samsung,s6sy792` without a binding update. DTS node at `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dts:481`. |
| 2 | `/soc@0/spmi@c440000/pmic@2` (`qcom,pm8150b`) | `error` / `validation` | `http://devicetree.org/schemas/mfd/qcom,spmi-pmic.yaml` | `'fuel-gauge@4000' does not match any of the regexes: ...` | `binding-gap` | `Documentation/devicetree/bindings/mfd/qcom,spmi-pmic.yaml:135-227` has no `^fuel-gauge@[0-9a-f]+$` entry and sets `additionalProperties: false` at line `250` (unchanged from `v7.3.9` `1dc40cd65935`). Shared `arch/arm64/boot/dts/qcom/pm8150b.dtsi:186-192` adds disabled `pm8150b_fg: fuel-gauge@4000` (in `ccf5257d78a6`, absent in `v7.3.9` `1dc40cd65935`). Also emitted on `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, `sm8250-oneplus-instantnoodlep.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb` in this tree. |
| 3 | `/soc@0/spmi@c440000/pmic@2` (`qcom,pm8150b`), prop `charger@1000` | `error` / `validation` | `http://devicetree.org/schemas/mfd/qcom,spmi-pmic.yaml` | `charger@1000: 'oneOf' conditional failed, one must be fixed: ...` (full text below) | `binding-gap` | `Documentation/devicetree/bindings/mfd/qcom,spmi-pmic.yaml:157-163` validates every enabled `^charger@[0-9a-f]+$` child against `oneOf` of only 4 unrelated schemas: `qcom,pm8916-lbc.yaml:21` (`qcom,pm8916-lbc`), `qcom,pm8941-charger.yaml:15-16` (`qcom,pm8226-charger`, `qcom,pm8941-charger`), `qcom,pm8941-coincell.yaml:22-25` (`qcom,pm8998-coincell`, `qcom,pm8941-coincell`), and `qcom,pmi8998-charger.yaml:15-16` (`qcom,pmi8998-charger`, `qcom,pm660-charger`). None covers `qcom,pm8150b-charger` (`pm8150b.dtsi:109-129`, added in `ccf5257d78a6`, updated in `07e2fa541429`). CPH2207 enables it with `qcom,monitor-only;` (`sm8250-oppo-cph2207.dts:708-717`), a repo-local driver property (`drivers/power/supply/qcom_pm8150b_charger.c:1372`) with no binding. `sm8250-oneplus-instantnoodlep.dtb` emits the same `charger@1000` `oneOf` error (without `qcom,monitor-only`); `sm8250-mtp`/`hdk`/`edo-pdx203` suppress it only because `pm8150b_charger` stays `status = "disabled"`. |
| 4 | `/soc@0/spmi@c440000/pmic@2/charger@1000` | `warning` / `unmatched` | none (`-m` unmatched) | `failed to match any schema with compatible: ['qcom,pm8150b-charger']` | `binding-gap` | `git grep -n pm8150b-charger Documentation/devicetree/bindings/` has 0 matches. Defined in shared `pm8150b.dtsi:109-129` (absent in `v7.3.9` `1dc40cd65935`, added in `ccf5257d78a6`); driver match at `drivers/power/supply/qcom_pm8150b_charger.c:1530`. Also emitted on `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, `sm8250-oneplus-instantnoodlep.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb` in this tree. |
| 5 | `/soc@0/spmi@c440000/pmic@2/fuel-gauge@4000` | `warning` / `unmatched` | none (`-m` unmatched) | `failed to match any schema with compatible: ['qcom,pm8150b-fg']` | `binding-gap` | `git grep -n pm8150b-fg Documentation/devicetree/bindings/` has 0 matches. Defined in shared `pm8150b.dtsi:186-192` (`status = "disabled"`, absent in `v7.3.9` `1dc40cd65935`, added in `ccf5257d78a6`); driver match at `drivers/power/supply/qcom_fg.c:1351`. Also emitted on `sm8250-mtp.dtb`, `sm8250-hdk.dtb`, `sm8250-oneplus-instantnoodlep.dtb`, and `sm8250-sony-xperia-edo-pdx203.dtb` in this tree. |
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

- **Output DTB:** `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb`, `123527` bytes (`+8` bytes vs `123519` bytes pre-edit, for `key-` on two node names), SHA-256 `2ea832166063be437bab654f50e75554b0634a7ff0f660efaf52ca67afb3d4b6`.
- **Target nodes confirmed present in decompiled DTB with `0` findings:** `charger@5c`, `fuel-gauge@55`, `battery`, `bluetooth`, `serial@998000`, plus `key-vol-up` and `key-vol-down` under `gpio-keys`.

## Device Status (Unchanged / Not Measured)

This work is strictly host-only (`uid=10000`, no `sudo`).

- **Device unchanged / not measured.** No flashing, `fastboot`, boot, reboot, deploy, `modprobe`, `insmod`, or `/lib/firmware` writes were performed.
- USB NCM gadget and on-device UI were untouched.
- No charging threshold, current limit, or voltage limit was changed (`qcom,monitor-only;` preserved on `&pm8150b_charger`).
- Touch stays closed; lock screen stays removed.
- All device-measurement checkboxes on issues `#25` and `#14` stay unticked.
