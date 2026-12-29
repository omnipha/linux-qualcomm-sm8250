# CPH2207 dtschema Validation (Issues #25, #26)

- **Date:** 2026-12-21
- **Branch / HEAD validated:** `mb014-bringup` at `01800c06015e`
- **Kernel release:** `7.3.9-g01800c06015e`
- **Scope:** Host-only schema validation of `mps,mp2650.yaml`, `qcom,qca6390-bt.yaml`, and `qcom/sm8250-oppo-cph2207.dtb`
- **Host:** Debian 13 (`trixie`), `aarch64`, unprivileged (`uid=10000`, no `sudo`), out-of-tree `/tmp/cph2207-dtschema-check`
- **Binding/DT changes made:** None (`0` schema-syntax or DT findings on validated bindings and target nodes)

## User-Local Tooling Installation

Install stayed strictly under `~/.local` (with temporary build headers unpacked in `/tmp/pyhdrs`, removed after the wheel built); no system paths were modified.

### Method

1. Bootstrapped user-local `pip` via `get-pip.py`:

   ```sh
   curl -fsSL https://bootstrap.pypa.io/get-pip.py -o /tmp/get-pip.py
   python3 /tmp/get-pip.py --user --break-system-packages
   ```

2. Plain `python3 -m pip install --user --break-system-packages dtschema yamllint` failed while building `pylibfdt-1.7.2.post2` from sdist (no prebuilt `aarch64` wheel on PyPI) because system `Python.h` (`libpython3.13-dev`) is not installed:

   ```text
   libfdt/libfdt_wrap.c:203:11: fatal error: Python.h: No such file or directory
   ```

   (`--break-system-packages` is required on Debian 13 due to `/usr/lib/python3.13/EXTERNALLY-MANAGED`.)

3. Unpacked `libpython3.13-dev` (`3.13.5-2+deb13u5`, matching installed `libpython3.13`) headers only into `/tmp/pyhdrs` without `sudo` or `dpkg` changes, compiled `pylibfdt` via `pip`, verified tools, and removed `/tmp/pyhdrs`:

   ```sh
   mkdir -p /tmp/pyhdrs && cd /tmp/pyhdrs
   apt-get download libpython3.13-dev
   dpkg-deb -x libpython3.13-dev_*.deb /tmp/pyhdrs/root
   export C_INCLUDE_PATH="/tmp/pyhdrs/root/usr/include/python3.13:/tmp/pyhdrs/root/usr/include"
   python3 -m pip install --user --break-system-packages dtschema yamllint
   export PATH="$HOME/.local/bin:$PATH"
   rm -rf /tmp/pyhdrs
   ```

### Tool versions

| Tool | Version | Location |
|---|---|---|
| Python | `3.13.5` | `/usr/bin/python3` |
| Clang (`LLVM=1`) | `Debian clang version 19.1.7 (3+b1)` | host toolchain |
| `pip` | `26.3.1` | `~/.local/lib/python3.13/site-packages/pip` |
| `dtschema` / `dt-validate` | `2026.12` | `~/.local/bin/dt-validate` |
| `pylibfdt` | `1.7.2.post2` | `~/.local/lib/python3.13/site-packages` |
| `yamllint` | `1.38.0` | `~/.local/bin/yamllint` |

`python3 -m pip check` exited `0` (`No broken requirements found.`).

## Binding Validation (`dt_binding_check`)

### Commands and exit codes

> Note: `Documentation/devicetree/bindings/Makefile:33` splits `DT_SCHEMA_FILES` on `:` (`$(subst :," -e ",$(DT_SCHEMA_FILES))`), not whitespace. Passing a space-separated pair matched zero YAML files (leaving `yamllint` and `dt-check-style` with empty input despite `make` exiting `0` because those targets end with `|| true`). Re-running with `:`-separated paths validated both files and their examples.

Initial space-separated invocation (matched 0 files; builds `processed-schema.json` and `scripts/dtc/dtc`):

```sh
make O=/tmp/cph2207-dtschema-check ARCH=arm64 LLVM=1 dt_binding_check \
  DT_SCHEMA_FILES="Documentation/devicetree/bindings/power/supply/mps,mp2650.yaml Documentation/devicetree/bindings/net/bluetooth/qcom,qca6390-bt.yaml"
# exit 0 (note: grep -F matched 0 files; yamllint/dt-check-style received no input files)
```

Valid colon-separated invocation:

```sh
make O=/tmp/cph2207-dtschema-check ARCH=arm64 LLVM=1 dt_binding_check \
  DT_SCHEMA_FILES="Documentation/devicetree/bindings/power/supply/mps,mp2650.yaml:Documentation/devicetree/bindings/net/bluetooth/qcom,qca6390-bt.yaml"
# exit 0
```

Direct per-file invocations (avoiding Makefile `|| true` masking):

```sh
dt-doc-validate -u Documentation/devicetree/bindings <yaml>
yamllint -f parsable -c Documentation/devicetree/bindings/.yamllint <yaml>
python3 scripts/dtc/dt-check-style <yaml>
dt-validate -s /tmp/cph2207-dtschema-check/Documentation/devicetree/bindings/processed-schema.json -m \
  /tmp/cph2207-dtschema-check/Documentation/devicetree/bindings/power/supply/mps,mp2650.example.dtb \
  /tmp/cph2207-dtschema-check/Documentation/devicetree/bindings/net/bluetooth/qcom,qca6390-bt.example.dtb
```

### Per-binding results

| Binding | `dt_binding_check` | `dt-doc-validate` | `yamllint` | `dt-check-style` | Example DTB `dt-validate -m` | Findings |
|---|---|---|---|---|---|---|
| `Documentation/devicetree/bindings/power/supply/mps,mp2650.yaml` | `exit 0` (`DTEX`, `DTC [C]`) | `exit 0` | `exit 0` | `exit 0` | `exit 0` (`340` B `.example.dtb`) | `0` errors, `0` warnings |
| `Documentation/devicetree/bindings/net/bluetooth/qcom,qca6390-bt.yaml` | `exit 0` (`DTEX`, `DTC [C]`) | `exit 0` | `exit 0` | `exit 0` | `exit 0` (`972` B `.example.dtb`) | `0` errors, `0` warnings |

Both schema IDs were verified present in `/tmp/cph2207-dtschema-check/Documentation/devicetree/bindings/processed-schema.json` (`5791` entries total):
- `http://devicetree.org/schemas/power/supply/mps,mp2650.yaml`
- `http://devicetree.org/schemas/net/bluetooth/qcom,qca6390-bt.yaml`
- `http://devicetree.org/schemas/power/supply/battery.yaml` (`simple-battery`)
- `http://devicetree.org/schemas/power/supply/bq27xxx.yaml` (`ti,bq28z610`)

## DTB Validation (`CHECK_DTBS=y`)

### Commands and exit codes

Running `CHECK_DTBS=y` without `.config` in the fresh `/tmp/cph2207-dtschema-check` directory failed with exit `2` (`Configuration file ".config" not found!`). Generating `omnipha_sm8250_defconfig` first allowed the exact validation command to run cleanly:

```sh
make O=/tmp/cph2207-dtschema-check ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig
# exit 0

make O=/tmp/cph2207-dtschema-check ARCH=arm64 LLVM=1 CHECK_DTBS=y qcom/sm8250-oppo-cph2207.dtb
# exit 0 (55 log lines; dt-validate runs with -m via scripts/Makefile.dtbs:74)

dt-validate -s /tmp/cph2207-dtschema-check/Documentation/devicetree/bindings/processed-schema.json \
  -l "mps,mp2650.yaml:qcom,qca6390-bt.yaml" \
  /tmp/cph2207-dtschema-check/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
# exit 0 (0 output lines)
```

- **Output DTB:** `arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb`, `123519` bytes, SHA-256 `459c65dededcb85e02eab596e6ef76b4fe34d3a3e57b5fd7d62c6be07426c670` (matches `Documentation/cph2207/mp2650-build-gate.md`).

### Findings split

| Node / group | Present & enabled in DTB | Findings |
|---|---|---|
| `charger@5c` (`mps,mp2650`, parent `i2c@994000` `okay`) | Yes | `0` |
| `fuel-gauge@55` (`ti,bq28z610`, parent `i2c@888000` `okay`) | Yes | `0` |
| `battery` (`simple-battery`) | Yes | `0` |
| `bluetooth` (`qcom,qca6390-bt`) | Yes | `0` |
| `serial@998000` (`qcom,geni-uart`, `status = "okay"`) | Yes | `0` |
| Pre-existing findings on other nodes (count only) | — | `6` |

- Note: `pmic@2/charger@1000` (`qcom,pm8150b-charger`) is counted among the `6` pre-existing other-node findings and is not one of the five target nodes above.

## Device Status (Unchanged / Not Measured)

This validation is strictly host-only (`uid=10000`, no `sudo`).

- No flashing, `fastboot`, boot, reboot, deployment, `modprobe`, `insmod`, or `/lib/firmware` writes were performed.
- USB data mode (NCM `18d1:d001`) and on-device UI (`omnipha-ui.service`, `gsettings`/`gschema`, `deck`) were untouched. Touch remains closed; lock screen remains removed.
- No DT content, binding schema, driver, or charging/battery threshold was changed.
- Device behavior for the MP2650 charger, battery node/`power-supplies` pairing, and QCA6390 Bluetooth serdev remains **not measured**; all device-measurement checkboxes on issues `#25` and `#26` stay unticked.
