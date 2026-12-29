# CPH2207 Host-Side `tmpfs`/OOM Guard for the Build Path (Issue #30)

- **Date:** 2026-12-29
- **Unit:** `CPH2207EEA` (unit `mb014`), kernel `7.3.9-g626df16b475b` (branch `mb014-bringup`, base HEAD `82c408fbb3da`), `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`
- **Scope:** Host-side documentation and root-gated proposals only (`uid=10000`, `sudo -n` `rc=1`). Nothing executed: no unit file written, no `tmpfiles.d` drop-in written, no service started/stopped/restarted/enabled/disabled, no sysfs/sysctl writes, no reboot, no display/lock-screen/suspend/USB/touch changes.
- **Links:** [STATUS.md](STATUS.md) · [status-details.md](status-details.md) · [mp2650-build-gate.md](mp2650-build-gate.md) · [dtb-pre-existing-findings.md](dtb-pre-existing-findings.md)

## Incident Evidence (2026-12-29, Measured by Supervisor)

Verbatim facts recorded by the supervisor on 2026-12-29:

- `findmnt -no FSTYPE,SIZE,USED,AVAIL /tmp` -> `tmpfs 5.6G 4.8G 755.4M` (87 % full, RAM-backed; `free -m` Swap 0; MemTotal `11687380 kB`)
- Stale out-of-tree build trees at fill time:

| Path | Size | Recorded mtime |
|---|---:|---|
| `/tmp/cph2207-mp2650-build` | `4.5G` | `2026-12-21 02:30` |
| `/tmp/cph2207-pwr-build` | `104M` | (not recorded) |
| `/tmp/cph2207-bt-build` | `104M` | (not recorded) |
| `/tmp/cph2207-dtb-findings` | `32M` | (not recorded) |
| `/tmp/cph2207-dtschema-check` | `30M` | (not recorded) |
| `/tmp/sup-dtbtest` | `30M` | (not recorded) |

- Journal `2026-12-29 11:35-11:39 UTC` (6 lines reported; 4 verbatim lines captured):

```text
A process of this unit has been killed by the OOM killer
openclaw-gateway.service: Main process exited, code=killed, status=9/KILL
openclaw-gateway.service: Consumed 15h 44min 43.017s CPU time, 9.7G memory peak
tmux-spawn-a332e284-...scope: Failed with result 'oom-kill'
```

- Worker session lost:
  - `run.exit` = `137`
  - `run.pipeline` = `0 137 0 0`
  - `sprintcx-agy status` -> `{"state":"absent","reasons":["no-session"]}`
- Gateway restart facts:
  - `systemctl --user show openclaw-gateway.service` -> `NRestarts=1`, `ActiveEnterTimestamp=Tue 2026-12-29 11:37:45 UTC`
- Mitigation already applied by supervisor (no data loss):
  - The six stale trees removed
  - `/tmp` `4.9G -> 110M (2 %)`
  - `MemAvailable` `3.9G -> 9.2G`
  - Kernel worktree unaffected (`git status --porcelain` empty, HEAD `82c408fbb3da` == `origin/mb014-bringup`)

### Post-mitigation live re-read (`uid=10000`, 2026-12-29)

```text
$ findmnt -no FSTYPE,SIZE,USED,AVAIL /tmp
tmpfs  5.6G 134.1M  5.4G

$ free -m
               total        used        free      shared  buff/cache   available
Mem:           11413        3412        5562         306        2979        8000
Swap:              0           0           0

$ systemctl --user show openclaw-gateway.service -p NRestarts -p ActiveEnterTimestamp
NRestarts=1
ActiveEnterTimestamp=Tue 2026-12-29 11:37:45 UTC

$ head -n 1 /proc/meminfo
MemTotal:       11687380 kB

$ cat /proc/sys/kernel/random/boot_id
7e4a724c-b619-47d7-a5dd-32b1510a8dfb
```

`/tmp` is near-empty (`134.1M` / `5.6G`, `3%` reported by `df -h /tmp`, `5.4G` available in `findmnt`). One older `30M` directory (`/tmp/cph2207-audio`, mtime `2026-12-28 04:53`) remains untouched in `/tmp`. No reboot occurred (`boot_id` unchanged).

Read-only runtime parameters observed on `openclaw-gateway.service` (PID `747554`) and `user-10000.slice` (no changes made):

- `FragmentPath=/home/user/.config/systemd/user/openclaw-gateway.service`, `DropInPaths=` (empty)
- `ExecStart` passes `--max-old-space-size=5706` (`~5.6 GiB` V8 old-space heap cap)
- `MemoryHigh=infinity`, `MemoryMax=infinity`, `MemoryCurrent=2733101056`, `MemoryPeak=2751766528` (since `11:37:45 UTC` restart)
- `OOMPolicy=continue`, `Restart=always`, `RestartSec=5`, `StartLimitBurst=10`, `StartLimitIntervalSec=300`
- `OOMScoreAdjust=200` (`/proc/747554/oom_score_adj` = `200`, `oom_score` = `882`)
- `Environment=TMPDIR=/tmp`
- `user-10000.slice`: `MemoryHigh=infinity`, `MemoryMax=infinity`, `MemoryCurrent=2899341312`; cgroup v2 controllers `cpu memory pids` are delegated to `user@10000.service`

## Build Output Location

### Measured constraint

- `/tmp` is RAM-backed `tmpfs` mounted via `/usr/lib/systemd/system/tmp.mount` with `Options=mode=1777,strictatime,nosuid,nodev,size=50%%,nr_inodes=1m`, producing a `5.6G` ceiling on this swapless (`Swap: 0`) `11.4 GiB` (`11687380 kB` `MemTotal`) board.
- `openclaw-gateway.service` reached `9.7G memory peak`. Combining a swapless `11.4 GiB` RAM budget, a `9.7G` peak gateway workload, and `4.8G` of stale out-of-tree kernel builds in RAM-backed `/tmp` leaves zero margin and triggers OOM kills across both the gateway and worker `tmux` scopes.
- Do not place out-of-tree kernel, module, DTB, or `dtschema` build outputs under `O=/tmp/...` on `mb014`.

### Concrete disk-backed alternative

- **Primary path:** `/var/tmp/mb014-build/<name>` — ext4 on `/dev/sda11`, matching the existing `mb014` `/var/tmp/` convention already documented in [bluetooth-firmware-staging.md](bluetooth-firmware-staging.md) and [status-details.md](status-details.md) (`/var/tmp/mb014-fw`, `/var/tmp/mb014-bluez`, `/var/tmp/deck-build-usr`). Note that `/usr/lib/tmpfiles.d/tmp.conf` runs `q /var/tmp 1777 root root 30d`, so untouched trees older than 30 days are reaped automatically.
- **Private alternative:** `$HOME/.cache/mb014-build/<name>` (`/home/user/.cache/mb014-build/<name>`) — same `/dev/sda11` ext4 filesystem, mode `0700` owned by `user:user`, and exempt from the system `systemd-tmpfiles-clean.timer` (requires explicit manual removal when finished).

### Verified writability and space (`uid=10000`, read-only check)

Nothing was created, moved, or deleted outside `/tmp`.

```text
$ findmnt -no SOURCE,FSTYPE,OPTIONS /
/dev/sda11 ext4 rw,noatime,errors=remount-ro,stripe=128

$ df -h /var/tmp
Filesystem      Size  Used Avail Use% Mounted on
/dev/sda11      221G   15G  196G   7% /

$ ls -ld /var/tmp /home/user/.cache
drwx------  9 user user 4096 Dec 21 02:46 /home/user/.cache
drwxrwxrwt  7 root root 4096 Dec 29 11:35 /var/tmp
```

Both `[ -w /var/tmp ]` and `[ -w /home/user/.cache ]` returned `0` for `uid=10000`, and `/dev/sda11` is mounted `rw` with `196G` available (`7%` used).

### Command form to use instead of `O=/tmp/...`

Kernel, modules, and DTB build (replaces `O=/tmp/cph2207-mp2650-build`):

```sh
mkdir -p /var/tmp/mb014-build/cph2207-mp2650-build
TMPDIR=/var/tmp/mb014-build/tmp \
make O=/var/tmp/mb014-build/cph2207-mp2650-build ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig

TMPDIR=/var/tmp/mb014-build/tmp \
make O=/var/tmp/mb014-build/cph2207-mp2650-build ARCH=arm64 LLVM=1 W=1 -j4 \
    Image Image.gz modules qcom/sm8250-oppo-cph2207.dtb \
    2>&1 | tee /var/tmp/mb014-build/cph2207-mp2650-build.log
```

DTB schema validation (replaces `O=/tmp/cph2207-dtb-findings`):

```sh
export PATH="$HOME/.local/bin:$PATH"
mkdir -p /var/tmp/mb014-build/cph2207-dtb-findings
TMPDIR=/var/tmp/mb014-build/tmp \
make O=/var/tmp/mb014-build/cph2207-dtb-findings ARCH=arm64 LLVM=1 omnipha_sm8250_defconfig

TMPDIR=/var/tmp/mb014-build/tmp \
make O=/var/tmp/mb014-build/cph2207-dtb-findings ARCH=arm64 LLVM=1 CHECK_DTBS=y \
    qcom/sm8250-oppo-cph2207.dtb

dt-validate -m -u Documentation/devicetree/bindings \
    -p /var/tmp/mb014-build/cph2207-dtb-findings/Documentation/devicetree/bindings/processed-schema.json \
    --json-output /var/tmp/mb014-build/cph2207-dtv-mu.json \
    /var/tmp/mb014-build/cph2207-dtb-findings/arch/arm64/boot/dts/qcom/sm8250-oppo-cph2207.dtb
```

Note: `-j4` (instead of `-j8`) reduces peak compiler RSS while the gateway is running; disk space is no longer a bottleneck on `/dev/sda11`. Remove finished build directories explicitly (`rm -rf /var/tmp/mb014-build/<name>`) once artifact checks are recorded.

## Gateway Headroom (Proposed Only — NOT Executed, Root-Gated)

> **Status:** Proposals only. No unit file, drop-in, or `tmpfiles.d` configuration was written or applied (`sudo -n` returned `rc=1`, and service restarts/remounts are prohibited under the owner constraints for this package). Every snippet below requires explicit owner approval before applying.

### 1. Gateway `MemoryMax` (plus optional `MemoryHigh` and slice ceiling)

`openclaw-gateway.service` is a user unit (`/home/user/.config/systemd/user/openclaw-gateway.service`), and `cpu memory pids` are already delegated to `user@10000.service`.

Proposed user-unit drop-in (path: `/home/user/.config/systemd/user/openclaw-gateway.service.d/10-oom-guard.conf`, NOT written):

```ini
[Service]
MemoryHigh=5G
MemoryMax=6G
Environment=TMPDIR=/var/tmp
```

Optional root-enforced ceiling on `user-10000.slice` so unprivileged units cannot collectively starve root services (path: `/etc/systemd/system/user-10000.slice.d/10-memory.conf`, NOT written):

```ini
[Slice]
MemoryHigh=8G
MemoryMax=9G
```

Apply commands (NOT executed — owner/root-gated):

```sh
# User unit drop-in (requires owner approval; restart prohibited in this package)
# install -d -m 0755 /home/user/.config/systemd/user/openclaw-gateway.service.d
# install -m 0644 10-oom-guard.conf /home/user/.config/systemd/user/openclaw-gateway.service.d/10-oom-guard.conf
# systemctl --user daemon-reload
# systemctl --user restart openclaw-gateway.service

# Root-enforced slice ceiling (root-gated)
# sudo install -d -m 0755 /etc/systemd/system/user-10000.slice.d
# sudo install -m 0644 10-memory.conf /etc/systemd/system/user-10000.slice.d/10-memory.conf
# sudo systemctl daemon-reload
```

Trade-offs against owner constraints:

- **No service restart now:** Drop-ins on `openclaw-gateway.service` do not bind the running PID until `daemon-reload` and a service restart (not allowed in this package).
- **Working set vs crash-loop risk:** `node` currently runs with `--max-old-space-size=5706` (`~5.6 GiB` V8 old space alone) and peaked at `9.7G`. A `MemoryMax=6G` ceiling reserves `~5.4 GiB` of the swapless `11.4 GiB` host for the kernel, `tmpfs`, `omnipha-ui`, `sshd`, USB rescue daemons, and builds, but risks throttling (`MemoryHigh=5G`) or cgroup OOM kills on heavy gateway turns. With `StartLimitBurst=10` and `StartLimitIntervalSec=300`, repeated kills would leave the unit stopped in `failed` state. Consider lowering `--max-old-space-size` (for example to `4096`) alongside `MemoryMax=6G`, or choosing `MemoryMax=7G` under a `9G` `user-10000.slice` cap.
- **USB data mode (`usb0` NCM rescue):** Positive. Bounding the gateway keeps `sshd` and USB NCM rescue helpers on `usb0` (`172.16.42.1/24`) protected from global OOM kills.
- **No suspend / display state:** Neutral on suspend and lock screen (`deck --unlocked` is unaffected). `omnipha-ui.service` runs outside `openclaw-gateway.service`, so capping only the gateway does not throttle the UI shell.

### 2. Gateway `OOMScoreAdjust`

Current measured value: `OOMScoreAdjust=200` (`/proc/747554/oom_score_adj` = `200`, `oom_score` = `882`).

Proposed drop-in setting (same `/home/user/.config/systemd/user/openclaw-gateway.service.d/10-oom-guard.conf` file, NOT written):

```ini
[Service]
OOMScoreAdjust=500
```

Raising `OOMScoreAdjust` from `200` to `500` instructs the kernel OOM killer to sacrifice the gateway **before** root services (`sshd`, `usb0` NCM rescue), `seatd`/`keel`/`deck`, and worker `tmux` scopes during global memory exhaustion. (By contrast, lowering `OOMScoreAdjust` below `0` or below the user manager's floor requires root/`CAP_SYS_RESOURCE`, and is not recommended here because protecting the gateway would put `sshd` and USB rescue ahead in the OOM queue.)

Optionally keep `OOMPolicy=continue` (current default) to avoid tearing down the gateway if only a short-lived child inside its cgroup is killed, or switch to `OOMPolicy=kill` to force a clean restart via `Restart=always` after any cgroup OOM kill.

Apply commands (NOT executed — owner/root-gated; combined with the `10-oom-guard.conf` restart above):

```sh
# systemctl --user daemon-reload
# systemctl --user restart openclaw-gateway.service
```

Trade-offs against owner constraints:

- **No service restart now:** Takes effect only after `daemon-reload` and a gateway restart (not allowed in this package).
- **USB data mode (`usb0`):** Strongly positive. Ensures the gateway is sacrificed ahead of `sshd` and `usb0` NCM rescue daemons under global OOM.
- **No suspend / display state:** Neutral on suspend and lock screen; protects `omnipha-ui.service` ahead of the gateway.
- **Gateway stability:** Higher score makes the gateway more likely to be killed first during unrelated host memory spikes (for example parallel kernel builds), incrementing `NRestarts` and dropping in-flight gateway turns. Combining this with disk-backed builds and Proposal 1 minimizes global OOM events.

### 3. `systemd-tmpfiles` age rule and `tmp.mount` size cap for `/tmp`

Verified on systemd `257 (257.13-1~deb13u1)` (`man 5 tmpfiles.d`, `man 5 systemd.mount`):

- `/usr/lib/tmpfiles.d/tmp.conf` currently sets `q /tmp 1777 root root 10d` and `q /var/tmp 1777 root root 30d`, run daily by `systemd-tmpfiles-clean.timer`. At fill time, `/tmp/cph2207-mp2650-build` (`2026-12-21 02:30`) was `~8.4` days old on `2026-12-29 11:35` — still inside the default `10d` window.
- **`tmpfiles.d(5)` age cleanup is time-based only — it has no byte-size cleanup rule.** (`q`/`Q` define btrfs quota groups and behave like `v`/`d` on `tmpfs`.)
- To enforce a **size** cap on `/tmp`, configure `size=` in a `tmp.mount` drop-in.
- `/etc/tmpfiles.d/omnipha-ui.conf` already protects live UI logs created before NTP steps the clock from `1970`:

```text
# Protect live UI logs created before NTP steps the clock from 1970 to current time.
x /tmp/deck.log
x /tmp/rudder.log
```

Proposed `tmpfiles.d` age override (path: `/etc/tmpfiles.d/tmp.conf`, shadowing `/usr/lib/tmpfiles.d/tmp.conf` while keeping `/etc/tmpfiles.d/omnipha-ui.conf` intact — NOT written):

```text
# Override /usr/lib/tmpfiles.d/tmp.conf: shorten /tmp retention from 10d to 2d
# so stale tmpfs trees are reaped before accumulating on this swapless 11.4 GiB host.
# /etc/tmpfiles.d/omnipha-ui.conf stays intact to protect /tmp/deck.log and /tmp/rudder.log.
q /tmp 1777 root root 2d
q /var/tmp 1777 root root 30d
```

Proposed `tmp.mount` size cap drop-in (path: `/etc/systemd/system/tmp.mount.d/10-size.conf` — NOT written):

```ini
[Mount]
Options=mode=1777,strictatime,nosuid,nodev,size=1G,nr_inodes=256k
```

(Alternative: `size=2G` if larger transient scratch files are needed; both stay well below the current `size=50%%` = `5.6G` default.)

Apply commands (NOT executed — root-gated):

```sh
# 1. Age rule (root-gated)
# sudo install -m 0644 tmp.conf /etc/tmpfiles.d/tmp.conf
# sudo systemd-tmpfiles --clean --dry-run

# 2. Size cap (root-gated)
# sudo install -d -m 0755 /etc/systemd/system/tmp.mount.d
# sudo install -m 0644 10-size.conf /etc/systemd/system/tmp.mount.d/10-size.conf
# sudo systemctl daemon-reload
# Takes effect at next boot, or immediately via:
# sudo mount -o remount,size=1G,nr_inodes=256k /tmp
```

Trade-offs against owner constraints:

- **No mount change / no reboot / no service change now:** Installing `/etc/tmpfiles.d/tmp.conf` applies at the next daily `systemd-tmpfiles-clean.timer` run; changing `tmp.mount` `Options=` requires either a reboot (prohibited here) or a root `mount -o remount`.
- **Pre-NTP 1970 mtimes and active temp files:** Keeping `/etc/tmpfiles.d/omnipha-ui.conf` protects `/tmp/deck.log` and `/tmp/rudder.log` (avoiding the earlier deleted-log regression noted in [status-details.md](status-details.md)). Run `systemd-tmpfiles --clean --dry-run` before enabling, because shortening `10d` -> `2d` will remove untouched staging directories, logs, or lock files older than 2 days (note `strictatime` refreshes atime on reads, and `/usr/lib/tmpfiles.d/x11.conf` already governs X11 socket dirs and `.X[0-9]*-lock`).
- **Size cap vs `ENOSPC`:** Capping `/tmp` at `1G` (or `2G`) turns a runaway `O=/tmp/...` build into a local `ENOSPC` failure instead of a host-wide OOM kill. Trade-off: legitimate `TMPDIR=/tmp` users (including `openclaw-gateway.service` unless switched to `TMPDIR=/var/tmp`) will also hit `ENOSPC` if they write more than `1G` (or `2G`) to `/tmp`.
- **USB data mode (`usb0`):** Strongly positive — bounds worst-case `tmpfs` RAM consumption so `sshd` and USB NCM rescue keep memory headroom.
- **No suspend / display state:** Neutral on suspend and lock screen, provided `omnipha-ui.conf` stays intact.

## Steps Left Root-Gated and Not Executed

- Writing `/etc/systemd/system/user-10000.slice.d/10-memory.conf` and running `sudo systemctl daemon-reload`
- Writing `/etc/tmpfiles.d/tmp.conf` and running `sudo systemd-tmpfiles --clean --dry-run`
- Writing `/etc/systemd/system/tmp.mount.d/10-size.conf` and remounting `/tmp` (or rebooting)
- Writing `/home/user/.config/systemd/user/openclaw-gateway.service.d/10-oom-guard.conf` and running `systemctl --user daemon-reload && systemctl --user restart openclaw-gateway.service` (deferred — service restart prohibited in this package)
- Any `OOMScoreAdjust` value below `0` / below the user-manager floor (requires root/`CAP_SYS_RESOURCE`; not recommended)
- Removing the remaining `30M` `/tmp/cph2207-audio` tree (left untouched; `/tmp` is already near-empty at `134.1M` / `5.6G`)
