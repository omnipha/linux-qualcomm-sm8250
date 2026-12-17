# Port log: `linux-7.2` (`c417c988e`) -> Linux `v7.3.9` (`1dc40cd65`)

Tracking issue: #16.

- Source archive branch: `linux-7.2` (`c417c988e`, tag `archive/main-linux-7.2-20261217`), 67 commits.
- Target base: `main` (`1dc40cd65`, upstream `v7.3.9`).
- Real base delta of grafted root `f5dd52d91` determined via `git diff v7.2 f5dd52d91` (85 files: 81 source files + 4 `.orig` backup files dropped).

## Upstream 7.3.9 subsumptions in `v7.2..f5dd52d91`

- `drivers/remoteproc/qcom_q6v5.c`, `drivers/remoteproc/qcom_q6v5.h`: handover IRQ race fix (`q6v5_handover_irq_enable`/`disable`, `IRQF_NO_AUTOEN`) is already in upstream v7.3.9.
- `arch/arm64/boot/dts/qcom/sm8250.dtsi`: `cam_mclk3_default` and `adsp_rpc_remote_heap_mem` (`adsp` fastrpc memory-region + `qcom,vmids`) are already in upstream v7.3.9.
- `drivers/gpu/drm/msm/dsi/dsi_host.c.orig`, `drivers/gpu/drm/panel/Kconfig.orig`, `drivers/gpu/drm/panel/Makefile.orig`, `include/drm/drm_mipi_dsi.h.orig`: stray patch backup files from 7.2 base, not ported.
- Note on `drivers/media/i2c/imx471.c`: upstream v7.3.9 added an Intel/RedHat ACPI-only driver (`SONY471A`/`TBE20A0`, no `of_match_table`, no `sony,imx471`, no DT regulators/GPIO). Retained the DT-enabled `sony,imx471` driver (mode 0644) for OnePlus 8 Pro.
- Port-structure notes:
  - `8ce0a4744` (PR #5 merge commit of `15c98917a` + `ea2f0aa9d`) is omitted as a linear history equivalent; both constituent commits are ported (`c7ee627ea` + `023101d33`).
  - `0a4b33bc5` (`AGENTS.md` branch policy) is already subsumed by setup commit `5a728dd73`.
  - Deferred `Documentation/instantnoodlep/STATUS.md` hunks from `398cbb77e` (`3a5b31efb`) and `73a45a46b` (`b56552e3c`) were applied in Group 5 as `0db514c5b` and `b6ad066bd` respectively.

## Commit mapping (chronological order of `linux-7.2`)

| # | Source | Author | Date | Group | Ported | Status | Subject / Notes |
|---|---|---|---|---|---|---|---|
| 1 | `f5dd52d91` | Gregor Sprint | 2026-11-14 | 1-base | `ccf5257d7` | adapted | media: i2c: imx471: drop executable file mode |
| 2 | `b56ee7a86` | Gregor Sprint | 2026-11-15 | 1-base | `c5f5ae794` | clean | sm8250: enable OnePlus focus and built-in panel |
| 3 | `15c98917a` | Gregor Sprint | 2026-11-20 | 5-docs | `c7ee627ea` | adapted | Documentation: add device table, OnePlus 8 Pro status and repo rules |
| 4 | `7e5c7b1ce` | Gregor Sprint | 2026-11-20 | 1-base | `7afbbb3a1` | clean | arm64: dts: qcom: persist RTC offset in PM8150 SDAM2 |
| 5 | `ea2f0aa9d` | Gregor Sprint | 2026-11-21 | 5-docs | `023101d33` | clean | docs: record RTC fix merge and closed issue 3 in status |
| 6 | `8ce0a4744` | sprintberlin | 2026-11-21 | 5-docs | - | dropped-upstream | Merge pull request #5 from omnipha/docs/s10-standard (constituents ported linearly) |
| 7 | `8cd047b96` | Gregor Sprint | 2026-11-21 | 2-defconfig | `8764c4d88` | clean | arm64: configs: sm8250: enable devfreq thermal cooling for Adreno |
| 8 | `f734656a5` | Gregor Sprint | 2026-11-21 | 5-docs | `b2d594a97` | clean | docs: record GPU devfreq cooling fix merge and closed issue 1 |
| 9 | `9763e16ad` | Gregor Sprint | 2026-11-21 | 2-defconfig | `b5c43ebe1` | clean | arm64: configs: sm8250: enable per-task I/O accounting |
| 10 | `391206d6a` | Gregor Sprint | 2026-11-21 | 5-docs | `015a7d00c` | clean | docs: record per-task I/O accounting fix merge and closed issue 2 |
| 11 | `b3c4a93fd` | Gregor Sprint | 2026-11-21 | 2-defconfig | `45a06bc84` | clean | arm64: configs: sm8250: boot SDX55M modem on MHI and enable WWAN |
| 12 | `0fd7956ae` | Gregor Sprint | 2026-11-21 | 5-docs | `0944c1704` | clean | docs: record SDX55M modem fix merge and closed issue 4 |
| 13 | `398cbb77e` | Gregor Sprint | 2026-11-21 | 3-drivers | `3a5b31efb` | adapted | bus: mhi: host: add a Sahara image loader for flashless modems |
| 14 | `36edc6c9f` | Gregor Sprint | 2026-11-22 | 1-base | `73b13ad76` | clean | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: use GIC MBI for PCIe2 MSIs |
| 15 | `e3ca1e7cc` | Gregor Sprint | 2026-11-22 | 4-oppo | `811770a4d` | clean | dt-bindings: arm: qcom: Add OPPO Find X3 Neo |
| 16 | `48f7cab4c` | Gregor Sprint | 2026-11-22 | 4-oppo | `42d9d00fd` | clean | arm64: dts: qcom: Add experimental OPPO Find X3 Neo |
| 17 | `8d36a4416` | Gregor Sprint | 2026-11-22 | 3-drivers | `24d4f5319` | clean | bus: mhi: host: handle the command mode of the Sahara protocol |
| 18 | `c1a3869ee` | Gregor Sprint | 2026-11-22 | 3-drivers | `2f28310c3` | clean | bus: mhi: host: bound Sahara command mode switches |
| 19 | `fd13b8006` | Gregor Sprint | 2026-11-23 | 3-drivers | `98158dbda` | clean | bus: mhi: host: bound Sahara READ_DATA batches to sixteen buffers |
| 20 | `d06f88df8` | Gregor Sprint | 2026-11-23 | 2-defconfig | `0314acb29` | clean | arm64: defconfig: enable MHI bus debugfs for the SDX55M boot trace |
| 21 | `200029a10` | Gregor Sprint | 2026-11-23 | 5-docs | `3a5b3b380` | clean | docs: instantnoodlep: add read-only MHI/Sahara boot trace script |
| 22 | `21b7690ad` | Gregor Sprint | 2026-11-23 | 5-docs | `4d03e9263` | clean | docs: instantnoodlep: document the boot trace run and add --redact |
| 23 | `4f49d0fc6` | Gregor Sprint | 2026-11-23 | 5-docs | `a5f0f9876` | clean | docs: instantnoodlep: add the reversible SDX55M input staging script |
| 24 | `f83a9642c` | Gregor Sprint | 2026-11-23 | 1-base | `149be492d` | adapted | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: hog the AP2MDM GPIOs |
| 25 | `e6d0deff9` | Gregor Sprint | 2026-11-23 | 3-drivers | `7885fe20d` | clean | mhi: host: add the EFS channel pair to the flashless SDX55M profile |
| 26 | `1a8787818` | Gregor Sprint | 2026-11-23 | 3-drivers | `9400087c1` | clean | mhi: host: collect the SDX55M RAM dump into the local devcoredump |
| 27 | `d7e8dec8f` | Gregor Sprint | 2026-11-24 | 5-docs | `849ce4756` | clean | docs: instantnoodlep: record Mission Mode result and add modem userspace notes |
| 28 | `753e1e700` | Gregor Sprint | 2026-11-24 | 5-docs | `c884f6a1d` | clean | docs: instantnoodlep: add the ModemManager patches and fix the reference pin |
| 29 | `b004cf780` | Gregor Sprint | 2026-11-24 | 5-docs | `3c25c5a77` | clean | docs: instantnoodlep: record modem registration with a matched firmware set |
| 30 | `6c71d80b5` | Gregor Sprint | 2026-11-24 | 2-defconfig | `1c2437106` | clean | arm64: defconfig: enable RMNET for SDX55 MHI data |
| 31 | `ac54a5c6c` | Gregor Sprint | 2026-11-25 | 5-docs | `779dbf44d` | clean | docs: instantnoodlep: record IPv4 mobile data over RMNET on one unit |
| 32 | `0a4b33bc5` | Gregor Sprint | 2026-11-25 | 5-docs | `5a728dd73` | dropped-upstream | docs: AGENTS: develop on main, feature branches only for larger issues (subsumed in setup commit `5a728dd73`) |
| 33 | `3f7ce1b5d` | Gregor Sprint | 2026-11-25 | 5-docs | `1db72d200` | clean | docs: instantnoodlep: add verified boot-image recipe |
| 34 | `303d44f64` | Gregor Sprint | 2026-11-25 | 5-docs | `5995feb84` | clean | docs: instantnoodlep: record the SDX55M M3 resume failure and the PM lock workaround |
| 35 | `5362269f6` | Gregor Sprint | 2026-11-25 | 5-docs | `297f49a17` | clean | docs: instantnoodlep: add clean-room SDX55 QMI LOC GNSS client and record measurements |
| 36 | `3c4e900f8` | Gregor Sprint | 2026-11-25 | 5-docs | `d4fea942d` | clean | docs: instantnoodlep: document ModemManager native GNSS and fallback path |
| 37 | `67a4e6bae` | Gregor Sprint | 2026-11-25 | 5-docs | `3479eba44` | clean | docs: instantnoodlep: correct GNSS boot ID and clarify runtime state |
| 38 | `1a82b8dbd` | Timo | 2026-10-25 | 3-drivers | `d99b1c14f` | adapted | dt-bindings: soc: qcom: Add OnePlus sensor device info |
| 39 | `953bf236c` | Timo | 2026-10-25 | 3-drivers | `5add09fbf` | adapted | soc: qcom: Add OnePlus sensor device info driver |
| 40 | `66b0b5c67` | Timo | 2026-10-25 | 3-drivers | `91a89ad95` | clean | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: Add sensor device info |
| 41 | `ab2fb6b86` | Timo | 2026-11-08 | 3-drivers | `0f4640e61` | clean | soc: qcom: oneplus-sensor-devinfo: Let the device tree fix the layout |
| 42 | `bdccb8106` | Timo | 2026-11-08 | 3-drivers | `b637cf6a7` | clean | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: Fix the magnetometer |
| 43 | `ea0633006` | Roman Kuraev | 2026-11-09 | 3-drivers | `02b4e90af` | clean | soc: qcom: oneplus-sensor-devinfo: support the legacy SMEM layout |
| 44 | `408ad2fbc` | Timo | 2026-11-09 | 3-drivers | `06f38c7e0` | clean | soc: qcom: oneplus-sensor-devinfo: Take the layout from the item size |
| 45 | `a5aef8083` | Timo | 2026-11-09 | 3-drivers | `452f44415` | clean | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: Use the default sensor layout |
| 46 | `e74b44556` | Timo | 2026-11-10 | 3-drivers | `aa12c6f77` | clean | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: Restore the MMC5603 direction |
| 47 | `1947acccf` | Timo | 2026-11-10 | 3-drivers | `2c541a34d` | adapted | misc: fastrpc: Do not restart invocations when the system suspends |
| 48 | `a6e6be330` | Gregor Sprint | 2026-11-25 | 2-defconfig | `0b219895b` | clean | arm64: defconfig: enable CONFIG_QCOM_ONEPLUS_SENSOR_DEVINFO |
| 49 | `0f8410266` | Gregor Sprint | 2026-11-27 | 5-docs | `15c17b034` | clean | Documentation: instantnoodlep: document measured SSC sensor status and architecture |
| 50 | `2620e8e64` | Gregor Sprint | 2026-11-27 | 3-drivers | `6ecfbf1e0` | clean | soc: qcom: oneplus-sensor-devinfo: honor sources-per-sensor layout from device tree |
| 51 | `a9a912406` | Gregor Sprint | 2026-11-27 | 3-drivers | `b4a37292e` | clean | arm64: dts: qcom: sm8250-oneplus-instantnoodlep: specify 2 sources per sensor |
| 52 | `7ee2154b2` | Gregor Sprint | 2026-11-27 | 5-docs | `142f22be6` | clean | Documentation: instantnoodlep: document MMC5603 magnetometer live verification and fix |
| 53 | `0b0656221` | Gregor Sprint | 2026-11-27 | 5-docs | `d69d85e38` | clean | Documentation: instantnoodlep: document post-reboot sensor verification and persistence |
| 54 | `0335ac086` | Gregor Sprint | 2026-11-29 | 5-docs | `2796fca77` | clean | Documentation: instantnoodlep: document modem autostart and Wi-Fi/cellular failover |
| 55 | `332bf2fdc` | Gregor Sprint | 2026-11-29 | 5-docs | `608f976d2` | clean | docs: instantnoodlep: add SDX55M runtime-PM udev rule and MM/NM sleep packages |
| 56 | `985739ddb` | Gregor Sprint | 2026-11-29 | 3-drivers | `69e793a2e` | adapted | power: supply: qcom_pm8150b_charger: add USB-A fallback detection and analog charge termination |
| 57 | `0b8494b9d` | Gregor Sprint | 2026-11-29 | 3-drivers | `07e2fa541` | clean | arm64: dts: qcom: add PM8150B usbin-src-change IRQ and instantnoodlep charger power-supply |
| 58 | `36a14419f` | Gregor Sprint | 2026-11-29 | 5-docs | `595b5b001` | clean | Documentation: instantnoodlep: document charging baseline measurements and PM8150B driver adaptation |
| 59 | `130c49287` | Gregor Sprint | 2026-11-29 | 3-drivers | `75d07becb` | clean | PCI: qcom / bus: mhi: add endpoint wakeup support and preserve PCIe link during WoWLAN |
| 60 | `11de916f1` | Gregor Sprint | 2026-11-29 | 3-drivers | `98af1dff2` | clean | wifi: ath11k: support Wake-on-WLAN for QCA6390 over PCIe across system sleep |
| 61 | `b51fdca4b` | Gregor Sprint | 2026-11-29 | 5-docs | `130faba51` | clean | docs: instantnoodlep: add NetworkManager WoWLAN connection preservation patch |
| 62 | `5e1f21f94` | Gregor Sprint | 2026-11-29 | 5-docs | `a90c04ae7` | clean | Documentation: instantnoodlep: document QCA6390 Wake-on-WLAN baseline measurements and driver adaptation |
| 63 | `ad3296cca` | Gregor Sprint | 2026-11-30 | 5-docs | `920675caa` | clean | Documentation: instantnoodlep: document PM8150B float voltage verification and register measurements |
| 64 | `73a45a46b` | Gregor Sprint | 2026-11-30 | 3-drivers | `b56552e3c` | adapted | power: supply: qcom_pm8150b_charger: enforce charging safety policy and JEITA thermal zones |
| 65 | `1ba19fcbc` | Gregor Sprint | 2026-12-02 | 3-drivers | `aff3346e3` | clean | bus: mhi / PCI: qcom: log failure registers and add link-recovery variants |
| 66 | `a01a3d67b` | Gregor Sprint | 2026-12-02 | 5-docs | `1a806337e` | clean | docs: instantnoodlep: add sdx55-modem-health reporter for modem-dead vs sim-missing |
| 67 | `c417c988e` | Gregor Sprint | 2026-12-02 | 5-docs | `cc9d4e227` | clean | docs: instantnoodlep: document SDX55M diagnostics, test plan, and staged boot image (#15) |
