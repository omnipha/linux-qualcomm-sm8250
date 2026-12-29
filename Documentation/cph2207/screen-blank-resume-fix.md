# CPH2207 `mb014-screen-blank` Resume Failure Analysis and Blank-Only Fix Proposal (Issue #28)

- **Date:** 2026-12-29
- **Unit:** `CPH2207EEA` (unit `mb014`), kernel `7.3.9-g626df16b475b` (`#20 SMP PREEMPT Sun Dec 20 20:40:51 CET 2026 aarch64`), branch `mb014-bringup` (base HEAD `45e444a352210640d56f495583b2b6f61ae850a6`), `boot_id` `7e4a724c-b619-47d7-a5dd-32b1510a8dfb`
- **Scope:** Host-only documentation and unexecuted root-gated proposals (`uid=10000`, `sudo -n` `rc=1`). No writes under `/etc`, `/usr/local`, `/run`, `/proc`, or `/sys`; no `systemctl` state changes; no signals sent to PID `622290` or PID `489`; no state-changing D-Bus calls (`SetActive`, `Lock`, `Inhibit`); no reboot; no display, backlight, touch, lock-screen, suspend, or USB changes.
- **Policy constraints:** Touch is closed (no touch tests proposed or designed). Lock screen stays removed (`deck --unlocked`, `99_cph2207-nolock.gschema.override`; no re-lock or lock-on-idle proposed). Sleep/suspend targets remain masked to `/dev/null`.
- **Links:** [STATUS.md](STATUS.md) · [status-details.md](status-details.md) (`2026-12-28 #28`, `2026-12-29`)

---

## (a) Failure Analysis: Why `AddUserActiveWatch` `WatchFired` Never Led to `SetActive(false)`

### Summary of the live-state discrepancy (`2026-12-28` vs `2026-12-29T12:20Z`)

Both snapshots must be recorded verbatim without conflating them:

1. **Prior blanked-panel snapshot** (`status-details.md`, `2026-12-28 #28` at `2026-12-28T02:45:30Z`, and supervisor context cited at `2026-12-29T12:1xZ`):
   - `card1-DSI-1`: `status=connected`, `enabled=disabled`, `dpms=Off`
   - `/sys/class/backlight/ae94000.dsi.0/bl_power`: `4` (`BACKLIGHT_POWER_OFF`, mtime `2026-12-21 18:20:49.929534370 +0000`)
   - `/sys/class/backlight/ae94000.dsi.0/brightness`: `400`, `actual_brightness`: `Invalid argument` (`-EINVAL`)
   - `/sys/class/graphics/fb0/blank`: `4` (`FB_BLANK_POWERDOWN`, mtime `2026-12-21 18:20:49.933534230 +0000`)
2. **Live read-only snapshot captured during this run (`2026-12-29T12:20:01Z`, re-confirmed `12:20:32Z` and `12:22:03Z`)**:
   - `card1-DSI-1`: `status=connected`, `enabled=enabled`, `dpms=On`
   - `/sys/class/backlight/ae94000.dsi.0/bl_power`: `0` (`BACKLIGHT_POWER_ON`, inode mtime `2026-12-29 11:41:31.286379251 +0000`; parent dir mtime `2026-12-29 11:39:32.958864419 +0000`)
   - `/sys/class/backlight/ae94000.dsi.0/brightness`: `400`, `actual_brightness`: `400`
   - `/sys/class/graphics/fb0/blank`: `4` (unchanged — see kernel note below)
   - `/proc/interrupts` actively incremented over read-only polls (`msm` IRQ `173`: `8365 -> 8374 -> 8383`; `dsi_isr` IRQ `174`: `2686 -> 2688 -> 2691 -> 2696`), confirming the DRM/DSI pipeline was powered on and running at `12:20–12:22Z`.
   - `fb0/blank=4` does **not** mean the DRM panel is off: `show_blank()` (`drivers/video/fbdev/core/fbsysfs.c:285`) prints `fb_info->blank`, which only updates in `fb_blank()` (`drivers/video/fbdev/core/fbmem.c:410`), not when a Wayland compositor (`keel`) unblanks via DRM atomic DPMS.
   - **What triggered the `bl_power` `4 -> 0` transition is unverified unprivileged** (root journal for `mb014-screen-blank.service` and `omnipha-ui.service`, and `deck`'s session bus, are unreadable as `uid=10000`). Note that `2026-12-29T11:41:31Z` is ~3m46s after the `11:37:45Z` OOM/gateway restart (`#30`) and >40 min before `12:22:03Z`, yet `mb014-screen-blank.service` (PID `622290`, still `active (running)`) did **not** re-blank the panel after 5 minutes — consistent with `my_watch == 0` / `resume_watch == 0` or an external wake bypassing the daemon's watch state. No visual/panel claim is made here.

### Verbatim read-only evidence (`uid=10000`, `2026-12-29T12:20Z–12:22Z`)

#### 1. Privilege, host identity, and unit files

```text
$ sudo -n true 2>&1; echo "sudo_rc=$?"; date -u +%Y-%m-%dT%H:%M:%SZ; uname -r; cat /proc/sys/kernel/random/boot_id; cat /proc/uptime
sudo: a password is required
sudo_rc=1
2026-12-29T12:20:01Z
7.3.9-g626df16b475b
7e4a724c-b619-47d7-a5dd-32b1510a8dfb
751043.16 5929687.45

$ stat -c '%y %s %a %U:%G %n' /etc/systemd/system/mb014-screen-blank.service /usr/local/bin/mb014-screen-blank.sh /usr/local/bin/mb014-screen-blank.py /etc/systemd/system/multi-user.target.wants/mb014-screen-blank.service /run/omnipha
2026-12-21 18:18:47.021826049 +0000 441 644 root:root /etc/systemd/system/mb014-screen-blank.service
2026-12-21 18:18:27.880807012 +0000 432 755 root:root /usr/local/bin/mb014-screen-blank.sh
2026-12-21 18:20:05.271101796 +0000 2952 755 root:root /usr/local/bin/mb014-screen-blank.py
2026-12-21 18:17:38.548244759 +0000 46 777 root:root /etc/systemd/system/multi-user.target.wants/mb014-screen-blank.service
1970-01-01 21:12:57.587999999 +0000 140 700 root:root /run/omnipha

$ sha256sum /usr/local/bin/mb014-screen-blank.py /usr/local/bin/mb014-screen-blank.sh /etc/systemd/system/mb014-screen-blank.service
44b99c8a2d4c04eac8a7515d9aae5aa47bcdfbe5c8d9a8714fdc0c76572173e6  /usr/local/bin/mb014-screen-blank.py
2299a073344d2aa622ed91904713955dbdc024b31a306b18e3ae056fb5fe7cd3  /usr/local/bin/mb014-screen-blank.sh
10ba680b48cfa5979a45c280cb81414c8c212cd02033ef0ace7840b76d506ea8  /etc/systemd/system/mb014-screen-blank.service
```

Installed Python/GLib package versions:

```text
$ dpkg -l python3-dbus python3-gi gir1.2-glib-2.0 2>&1 | tail -n 5
||/ Name                  Version          Architecture Description
+++-=====================-================-============-=========================================================
ii  gir1.2-glib-2.0:arm64 2.84.4-3~deb13u5 arm64        Introspection data for GLib, GObject, Gio and GModule
ii  python3-dbus          1.4.0-1          arm64        simple interprocess messaging system (Python 3 interface)
ii  python3-gi            3.50.0-4+b1      arm64        Python 3 bindings for gobject-introspection libraries
```

#### 2. `journalctl -u mb014-screen-blank.service --since "2026-12-21"` (and Python tracebacks)

Unprivileged `uid=10000` is not in `adm` or `systemd-journal`. The command exits `0` and returns only the 91 lines from the **pre-root failed attempts** between `18:17:39` and `18:18:39` (before the unit ran as root and before `mb014-screen-blank.py` was edited at `18:20:05`, which shifted `import dbus` from line `9` to line `8` and `bus = dbus.SessionBus()` from line `16` to line `15`):

```text
$ journalctl -u mb014-screen-blank.service --since "2026-12-21" --no-pager
Hint: You are currently not seeing messages from other users and the system.
      Users in groups 'adm', 'systemd-journal' can see all messages.
      Pass -q to turn off this notice.
Dec 21 18:17:39 cph2207 python3[621787]: Traceback (most recent call last):
Dec 21 18:17:39 cph2207 python3[621787]:   File "/usr/local/bin/mb014-screen-blank.py", line 9, in <module>
Dec 21 18:17:39 cph2207 python3[621787]:     import dbus
Dec 21 18:17:39 cph2207 python3[621787]: ModuleNotFoundError: No module named 'dbus'
Dec 21 18:17:49 cph2207 python3[621802]: Traceback (most recent call last):
Dec 21 18:17:49 cph2207 python3[621802]:   File "/usr/local/bin/mb014-screen-blank.py", line 9, in <module>
Dec 21 18:17:49 cph2207 python3[621802]:     import dbus
Dec 21 18:17:49 cph2207 python3[621802]: ModuleNotFoundError: No module named 'dbus'
Dec 21 18:17:57 cph2207 python3[621874]: Traceback (most recent call last):
Dec 21 18:17:57 cph2207 python3[621874]:   File "/usr/local/bin/mb014-screen-blank.py", line 16, in <module>
Dec 21 18:17:57 cph2207 python3[621874]:     bus = dbus.SessionBus()
Dec 21 18:17:57 cph2207 python3[621874]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 209, in __new__
Dec 21 18:17:57 cph2207 python3[621874]:     return Bus.__new__(cls, Bus.TYPE_SESSION, private=private,
Dec 21 18:17:57 cph2207 python3[621874]:            ~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Dec 21 18:17:57 cph2207 python3[621874]:                        mainloop=mainloop)
Dec 21 18:17:57 cph2207 python3[621874]:                        ^^^^^^^^^^^^^^^^^^
Dec 21 18:17:57 cph2207 python3[621874]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 99, in __new__
Dec 21 18:17:57 cph2207 python3[621874]:     bus = BusConnection.__new__(subclass, bus_type, mainloop=mainloop)
Dec 21 18:17:57 cph2207 python3[621874]:   File "/usr/lib/python3/dist-packages/dbus/bus.py", line 120, in __new__
Dec 21 18:17:57 cph2207 python3[621874]:     bus = cls._new_for_bus(address_or_type, mainloop=mainloop)
Dec 21 18:17:57 cph2207 python3[621874]: dbus.exceptions.DBusException: org.freedesktop.DBus.Error.AccessDenied: Failed to connect to socket /run/omnipha/bus: Permission denied
Dec 21 18:18:07 cph2207 python3[621881]: Traceback (most recent call last):
Dec 21 18:18:07 cph2207 python3[621881]:   File "/usr/local/bin/mb014-screen-blank.py", line 16, in <module>
Dec 21 18:18:07 cph2207 python3[621881]:     bus = dbus.SessionBus()
Dec 21 18:18:07 cph2207 python3[621881]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 209, in __new__
Dec 21 18:18:07 cph2207 python3[621881]:     return Bus.__new__(cls, Bus.TYPE_SESSION, private=private,
Dec 21 18:18:07 cph2207 python3[621881]:            ~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Dec 21 18:18:07 cph2207 python3[621881]:                        mainloop=mainloop)
Dec 21 18:18:07 cph2207 python3[621881]:                        ^^^^^^^^^^^^^^^^^^
Dec 21 18:18:07 cph2207 python3[621881]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 99, in __new__
Dec 21 18:18:07 cph2207 python3[621881]:     bus = BusConnection.__new__(subclass, bus_type, mainloop=mainloop)
Dec 21 18:18:07 cph2207 python3[621881]:   File "/usr/lib/python3/dist-packages/dbus/bus.py", line 120, in __new__
Dec 21 18:18:07 cph2207 python3[621881]:     bus = cls._new_for_bus(address_or_type, mainloop=mainloop)
Dec 21 18:18:07 cph2207 python3[621881]: dbus.exceptions.DBusException: org.freedesktop.DBus.Error.AccessDenied: Failed to connect to socket /run/omnipha/bus: Permission denied
Dec 21 18:18:17 cph2207 python3[621917]: Traceback (most recent call last):
Dec 21 18:18:17 cph2207 python3[621917]:   File "/usr/local/bin/mb014-screen-blank.py", line 16, in <module>
Dec 21 18:18:17 cph2207 python3[621917]:     bus = dbus.SessionBus()
Dec 21 18:18:17 cph2207 python3[621917]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 209, in __new__
Dec 21 18:18:17 cph2207 python3[621917]:     return Bus.__new__(cls, Bus.TYPE_SESSION, private=private,
Dec 21 18:18:17 cph2207 python3[621917]:            ~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Dec 21 18:18:17 cph2207 python3[621917]:                        mainloop=mainloop)
Dec 21 18:18:17 cph2207 python3[621917]:                        ^^^^^^^^^^^^^^^^^^
Dec 21 18:18:17 cph2207 python3[621917]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 99, in __new__
Dec 21 18:18:17 cph2207 python3[621917]:     bus = BusConnection.__new__(subclass, bus_type, mainloop=mainloop)
Dec 21 18:18:17 cph2207 python3[621917]:   File "/usr/lib/python3/dist-packages/dbus/bus.py", line 120, in __new__
Dec 21 18:18:17 cph2207 python3[621917]:     bus = cls._new_for_bus(address_or_type, mainloop=mainloop)
Dec 21 18:18:17 cph2207 python3[621917]: dbus.exceptions.DBusException: org.freedesktop.DBus.Error.AccessDenied: Failed to connect to socket /run/omnipha/bus: Permission denied
Dec 21 18:18:27 cph2207 python3[621955]: Traceback (most recent call last):
Dec 21 18:18:27 cph2207 python3[621955]:   File "/usr/local/bin/mb014-screen-blank.py", line 16, in <module>
Dec 21 18:18:27 cph2207 python3[621955]:     bus = dbus.SessionBus()
Dec 21 18:18:27 cph2207 python3[621955]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 209, in __new__
Dec 21 18:18:27 cph2207 python3[621955]:     return Bus.__new__(cls, Bus.TYPE_SESSION, private=private,
Dec 21 18:18:27 cph2207 python3[621955]:            ~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Dec 21 18:18:27 cph2207 python3[621955]:                        mainloop=mainloop)
Dec 21 18:18:27 cph2207 python3[621955]:                        ^^^^^^^^^^^^^^^^^^
Dec 21 18:18:27 cph2207 python3[621955]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 99, in __new__
Dec 21 18:18:27 cph2207 python3[621955]:     bus = BusConnection.__new__(subclass, bus_type, mainloop=mainloop)
Dec 21 18:18:27 cph2207 python3[621955]:   File "/usr/lib/python3/dist-packages/dbus/bus.py", line 120, in __new__
Dec 21 18:18:27 cph2207 python3[621955]:     bus = cls._new_for_bus(address_or_type, mainloop=mainloop)
Dec 21 18:18:27 cph2207 python3[621955]: dbus.exceptions.DBusException: org.freedesktop.DBus.Error.AccessDenied: Failed to connect to socket /run/omnipha/bus: Permission denied
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622021]: /usr/local/bin/mb014-screen-blank.sh: 5: cannot open /proc/489/environ: Permission denied
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]: Traceback (most recent call last):
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:   File "/usr/local/bin/mb014-screen-blank.py", line 16, in <module>
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:     bus = dbus.SessionBus()
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 209, in __new__
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:     return Bus.__new__(cls, Bus.TYPE_SESSION, private=private,
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:            ~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:                        mainloop=mainloop)
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:                        ^^^^^^^^^^^^^^^^^^
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 99, in __new__
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:     bus = BusConnection.__new__(subclass, bus_type, mainloop=mainloop)
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:   File "/usr/lib/python3/dist-packages/dbus/bus.py", line 120, in __new__
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]:     bus = cls._new_for_bus(address_or_type, mainloop=mainloop)
Dec 21 18:18:28 cph2207 mb014-screen-blank.sh[622015]: dbus.exceptions.DBusException: org.freedesktop.DBus.Error.NotSupported: Unable to autolaunch a dbus-daemon without a $DISPLAY for X11
Dec 21 18:18:38 cph2207 mb014-screen-blank.sh[622034]: /usr/local/bin/mb014-screen-blank.sh: 5: cannot open /proc/489/environ: Permission denied
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]: Traceback (most recent call last):
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:   File "/usr/local/bin/mb014-screen-blank.py", line 16, in <module>
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:     bus = dbus.SessionBus()
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 209, in __new__
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:     return Bus.__new__(cls, Bus.TYPE_SESSION, private=private,
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:            ~~~~~~~~~~~^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:                        mainloop=mainloop)
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:                        ^^^^^^^^^^^^^^^^^^
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:   File "/usr/lib/python3/dist-packages/dbus/_dbus.py", line 99, in __new__
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:     bus = BusConnection.__new__(subclass, bus_type, mainloop=mainloop)
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:   File "/usr/lib/python3/dist-packages/dbus/bus.py", line 120, in __new__
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]:     bus = cls._new_for_bus(address_or_type, mainloop=mainloop)
Dec 21 18:18:39 cph2207 mb014-screen-blank.sh[622029]: dbus.exceptions.DBusException: org.freedesktop.DBus.Error.NotSupported: Unable to autolaunch a dbus-daemon without a $DISPLAY for X11
```

Queries targeting the current root-owned `MainPID=622290` return no visible entries unprivileged (root journal is **root-gated**):

```text
$ journalctl _PID=622290 --no-pager -o short-iso 2>&1
Hint: You are currently not seeing messages from other users and the system.
      Users in groups 'adm', 'systemd-journal' can see all messages.
      Pass -q to turn off this notice.
-- No entries --

$ journalctl _SYSTEMD_UNIT=mb014-screen-blank.service --since "2026-12-21 18:19:00" --no-pager -o short-iso 2>&1
Hint: You are currently not seeing messages from other users and the system.
      Users in groups 'adm', 'systemd-journal' can see all messages.
      Pass -q to turn off this notice.
-- No entries --
```

Root-gated command to capture the missing `MainPID=622290` log lines (**NOT executed**):

```sh
journalctl -u mb014-screen-blank.service --since "2026-12-21 18:19:00" --no-pager -o short-iso
```

#### 3. `systemctl is-enabled`, `systemctl status`, and `systemctl show mb014-screen-blank.service`

```text
$ systemctl is-enabled mb014-screen-blank.service
enabled

$ systemctl status mb014-screen-blank.service --no-pager -l
● mb014-screen-blank.service - mb014 screen blank after 5 min idle (no suspend)
     Loaded: loaded (/etc/systemd/system/mb014-screen-blank.service; enabled; preset: enabled)
     Active: active (running) since Mon 2026-12-21 18:20:05 UTC; 1 week 0 days ago
 Invocation: dd985a96924149c4a6be29fb82f61ddc
   Main PID: 622290 (python3)
      Tasks: 1 (limit: 14207)
     Memory: 16.5M (peak: 16.6M)
        CPU: 266ms
     CGroup: /system.slice/mb014-screen-blank.service
             └─622290 /usr/bin/python3 /usr/local/bin/mb014-screen-blank.py
```

Key/full output of `systemctl show mb014-screen-blank.service --no-pager`:

```text
Type=simple
ExitType=main
Restart=on-failure
RestartMode=normal
NotifyAccess=none
RestartUSec=10s
RestartSteps=0
RestartMaxDelayUSec=infinity
RestartUSecNext=10s
TimeoutStartUSec=1min 30s
TimeoutStopUSec=1min 30s
TimeoutAbortUSec=1min 30s
TimeoutStartFailureMode=terminate
TimeoutStopFailureMode=terminate
RuntimeMaxUSec=infinity
RuntimeRandomizedExtraUSec=0
WatchdogUSec=0
WatchdogTimestampMonotonic=0
RootDirectoryStartOnly=no
RemainAfterExit=no
GuessMainPID=yes
MainPID=622290
ControlPID=0
FileDescriptorStoreMax=0
NFileDescriptorStore=0
FileDescriptorStorePreserve=restart
StatusErrno=0
Result=success
ReloadResult=success
CleanResult=success
LiveMountResult=success
UID=[not set]
GID=[not set]
NRestarts=0
OOMPolicy=stop
ReloadSignal=1
ExecMainStartTimestamp=Mon 2026-12-21 18:20:05 UTC
ExecMainStartTimestampMonotonic=81447530485
ExecMainExitTimestampMonotonic=0
ExecMainHandoffTimestamp=Mon 2026-12-21 18:20:05 UTC
ExecMainHandoffTimestampMonotonic=81447556418
ExecMainPID=622290
ExecMainCode=0
ExecMainStatus=0
ExecStart={ path=/usr/local/bin/mb014-screen-blank.sh ; argv[]=/usr/local/bin/mb014-screen-blank.sh ; ignore_errors=no ; start_time=[n/a] ; stop_time=[n/a] ; pid=0 ; code=(null) ; status=0/0 }
ExecStartEx={ path=/usr/local/bin/mb014-screen-blank.sh ; argv[]=/usr/local/bin/mb014-screen-blank.sh ; flags= ; start_time=[n/a] ; stop_time=[n/a] ; pid=0 ; code=(null) ; status=0/0 }
Slice=system.slice
ControlGroup=/system.slice/mb014-screen-blank.service
ControlGroupId=26657
MemoryCurrent=17395712
MemoryPeak=17489920
MemorySwapCurrent=0
MemorySwapPeak=0
MemoryZSwapCurrent=[not set]
MemoryZSwapPeak=[not set]
MemoryAvailable=9284399104
EffectiveMemoryMax=11967877120
EffectiveMemoryHigh=11967877120
CPUUsageNSec=266840000
TasksCurrent=1
EffectiveTasksMax=14207
Environment=XDG_RUNTIME_DIR=/run/omnipha LD_LIBRARY_PATH=/opt/omnipha/wayland-1.24/lib/aarch64-linux-gnu
StandardInput=null
StandardOutput=journal
StandardError=inherit
Id=mb014-screen-blank.service
Names=mb014-screen-blank.service
Requires=system.slice sysinit.target
Wants=omnipha-ui.service
WantedBy=multi-user.target
Conflicts=shutdown.target
Before=shutdown.target multi-user.target
After=systemd-journald.socket basic.target omnipha-ui.service sysinit.target system.slice
Description=mb014 screen blank after 5 min idle (no suspend)
LoadState=loaded
ActiveState=active
FreezerState=running
SubState=running
FragmentPath=/etc/systemd/system/mb014-screen-blank.service
UnitFileState=enabled
UnitFilePreset=enabled
StateChangeTimestamp=Mon 2026-12-21 18:20:05 UTC
ActiveEnterTimestamp=Mon 2026-12-21 18:20:05 UTC
InvocationID=dd985a96924149c4a6be29fb82f61ddc
```

*(Non-essential default/accounting lines omitted for readability; full unredacted `systemctl show` was inspected read-only on host.)*

#### 4. Process state (`PID 489` and `PID 622290`)

```text
$ ps -p 622290,489 -o pid,ppid,user,uid,stat,lstart,etime,time,nlwp,wchan:16,args
    PID    PPID USER       UID STAT                  STARTED     ELAPSED     TIME NLWP WCHAN            COMMAND
    489     458 root         0 Sl   Sun Dec 20 19:42:43 2026  8-16:40:04 00:08:25    5 -                /usr/libexec/deck --unlocked
 622290       1 root         0 Ss   Mon Dec 21 18:20:05 2026  7-18:02:42 00:00:00    1 -                /usr/bin/python3 /usr/local/bin/mb014-screen-blank.py

$ grep -E '^(State|VmRSS|VmPeak|Threads|voluntary_ctxt_switches|nonvoluntary_ctxt_switches):' /proc/622290/status
State:	S (sleeping)
VmPeak:	   38000 kB
VmRSS:	   18612 kB
Threads:	1
voluntary_ctxt_switches:	145
nonvoluntary_ctxt_switches:	91

$ cat /proc/622290/wchan; ls -la /proc/622290/fd; cat /proc/622290/environ
0
ls: cannot open directory '/proc/622290/fd': Permission denied
cat: /proc/622290/environ: Permission denied

$ cat /proc/622290/stat
622290 (python3) S 1 622290 622290 0 -1 4194560 3945 706 4 0 15 3 2 4 20 0 1 0 8144753 38912000 4718 18446744073709551615 1 1 0 0 0 0 0 16781312 2 0 0 0 17 0 0 0 0 0 0 0 0 0 0 0 0 0 0
```

`PID 622290` has run continuously for `7-18:02:42` with `NRestarts=0`, `0.266 s` total CPU (`utime=15`, `stime=3` clock ticks), and only `145` voluntary context switches — completely idle inside `GLib.MainLoop().run()`.

#### 5. Read-only panel sysfs, IRQ deltas, and `uid=10000` D-Bus probes

```text
$ stat -c '%y %s %a %U:%G %n' /sys/class/drm/card1-DSI-1/dpms /sys/class/drm/card1-DSI-1/enabled /sys/class/drm/card1-DSI-1/status /sys/class/backlight/ae94000.dsi.0/bl_power /sys/class/backlight/ae94000.dsi.0/brightness /sys/class/backlight/ae94000.dsi.0/actual_brightness /sys/class/graphics/fb0/blank /run/omnipha
2026-12-29 12:20:01.229822474 +0000 4096 444 root:root /sys/class/drm/card1-DSI-1/dpms
2026-12-29 12:20:01.229822474 +0000 4096 444 root:root /sys/class/drm/card1-DSI-1/enabled
2026-12-29 12:20:01.229822474 +0000 4096 644 root:root /sys/class/drm/card1-DSI-1/status
2026-12-29 11:41:31.286379251 +0000 4096 644 root:root /sys/class/backlight/ae94000.dsi.0/bl_power
2026-12-29 12:20:01.225822724 +0000 4096 644 root:root /sys/class/backlight/ae94000.dsi.0/brightness
2026-12-29 12:20:01.225822724 +0000 4096 444 root:root /sys/class/backlight/ae94000.dsi.0/actual_brightness
2026-12-29 12:20:01.229822474 +0000 4096 644 root:root /sys/class/graphics/fb0/blank
1970-01-01 21:12:57.587999999 +0000 140 700 root:root /run/omnipha

$ date -u +%Y-%m-%dT%H:%M:%SZ; for f in /sys/class/drm/card1-DSI-1/dpms /sys/class/drm/card1-DSI-1/enabled /sys/class/drm/card1-DSI-1/status /sys/class/backlight/ae94000.dsi.0/bl_power /sys/class/backlight/ae94000.dsi.0/brightness /sys/class/backlight/ae94000.dsi.0/actual_brightness /sys/class/graphics/fb0/blank; do printf "%s=" "$f"; cat "$f" 2>&1; done
2026-12-29T12:22:03Z
/sys/class/drm/card1-DSI-1/dpms=On
/sys/class/drm/card1-DSI-1/enabled=enabled
/sys/class/drm/card1-DSI-1/status=connected
/sys/class/backlight/ae94000.dsi.0/bl_power=0
/sys/class/backlight/ae94000.dsi.0/brightness=400
/sys/class/backlight/ae94000.dsi.0/actual_brightness=400
/sys/class/graphics/fb0/blank=4

$ grep -E "128:|173:|174:|178:|179:|181:" /proc/interrupts   # at 12:22:03Z (vs 12:20Z: 173=8365, 174=2686)
 128:         14          0          0          0          0          0          0          0  pmic_arb                524301 Edge      pm8941_pwrkey
 173:       8383          0          0          0          0          0          0          0  msm_mdss                   0 Edge      msm
 174:       2696          0          0          0          0          0          0          0  msm_mdss                   4 Edge      dsi_isr
 178:          6          0          0          0          0          0          0          0  spmi-gpio                  5 Edge      Volume Up
 179:          4          0          0          0          0          0          0          0  spmi-gpio                  6 Edge      Volume Down
 181:      16692          0          0          0          0          0          0          0  msmgpio                   39 Level     s6sy761_irq
```

*(Note: `bl_power` kept inode mtime `2026-12-29 11:41:31.286379251 +0000` across repeated `stat` calls, while sibling attributes created fresh kernfs inode timestamps at `12:20:01` and `12:20:19`. The directory `/sys/class/backlight/ae94000.dsi.0/` has mtime `2026-12-29 11:39:32.958864419 +0000`.)*

Read-only queries on `uid=10000`'s session bus (confirming it is **not** `deck`'s bus under `/run/omnipha`):

```text
$ echo "DBUS_SESSION_BUS_ADDRESS=${DBUS_SESSION_BUS_ADDRESS-<unset>}"; echo "XDG_RUNTIME_DIR=${XDG_RUNTIME_DIR-<unset>}"
DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/10000/bus
XDG_RUNTIME_DIR=/run/user/10000

$ gdbus call --session --dest org.freedesktop.DBus --object-path /org/freedesktop/DBus --method org.freedesktop.DBus.ListNames
(['org.freedesktop.DBus', 'org.freedesktop.systemd1', ':1.3', ':1.653', ':1.8', ':1.4', ':1.654', 'org.pulseaudio.Server', ':1.5', ':1.6'],)

$ gdbus call --session --dest org.gnome.ScreenSaver --object-path /org/gnome/ScreenSaver --method org.gnome.ScreenSaver.GetActive
Error: GDBus.Error:org.freedesktop.DBus.Error.ServiceUnknown: The name org.gnome.ScreenSaver was not provided by any .service files

$ gdbus call --session --dest org.gnome.Mutter.IdleMonitor --object-path /org/gnome/Mutter/IdleMonitor/Core --method org.gnome.Mutter.IdleMonitor.GetIdletime
Error: GDBus.Error:org.freedesktop.DBus.Error.ServiceUnknown: The name org.gnome.Mutter.IdleMonitor was not provided by any .service files

$ gsettings get org.gnome.desktop.session idle-delay; gsettings get org.gnome.desktop.screensaver idle-activation-enabled; gsettings get org.gnome.desktop.screensaver lock-enabled; gsettings get org.gnome.desktop.screensaver lock-delay
uint32 0
false
false
uint32 0
```

Relevant `/tmp/deck.log` lines (unchanged pre-NTP `1970-01-01` log from `PID 489` startup):

```text
phosh-polkit-auth-agent-Message: 21:12:57.630: PolKit failed to properly get our session: No session for pid 489
phosh-polkit-auth-agent-Message: 21:12:57.630: Auth agent failed to register: No session for pid 489
...
(deck:489): phosh-screen-saver-manager-WARNING **: 21:12:58.172: Failed to get session: GDBus.Error:org.freedesktop.login1.NoSuchSession: No session '1' known
```

### Exact failing code paths (current daemon vs `deck` binary and source)

All line numbers below match the live `/usr/local/bin/mb014-screen-blank.py` (`2952` B, SHA-256 `44b99c8a...73e6`) and `/home/user/github_repos/deck/src/{idle-manager,screen-saver-manager}.c` (verified against disassembly of `/usr/libexec/deck`, mtime `2026-12-20 15:03:39`).

```text
mb014-screen-blank.py
  arm_idle_watch()    [L48-58]: bus.get_object() [L51] outside try:; AddIdleWatch(300000) [L54]
  arm_active_watch()  [L60-70]: bus.get_object() [L63] outside try:; AddUserActiveWatch() [L66]
                                on DBusException -> print & return [L67-69], NO retry, NO unblank, NO exit
  on_watch_dispatch() [L72-84]:
    if handle == my_watch:      [L74]
      set_active(True)          [L76]  <-- blanks synchronously BEFORE arming resume watch
      my_watch = 0              [L77]  <-- never calls RemoveWatch()!
      arm_active_watch()        [L78]  <-- if this fails, my_watch=0 and resume_watch=0 forever
    elif handle == resume_watch:[L79]  <-- ONLY code path in the entire daemon that calls SetActive(False)
      set_active(False)         [L81]
      resume_watch = 0          [L82]
      arm_idle_watch()          [L83]
```

#### Proven code defects (directly observable without root journal)

1. **Silent permanent deadlock when `AddUserActiveWatch()` fails (`L60–78`):** `on_watch_dispatch()` calls `set_active(True)` (`L76`) *before* calling `arm_active_watch()` (`L78`) and unconditionally clears `my_watch = 0` (`L77`). If `mon.AddUserActiveWatch()` raises `dbus.DBusException` (`L66–69`), it prints and returns with `my_watch == 0` and `resume_watch == 0`, no retry timer, no `SetActive(False)` rollback, and no non-zero exit — so `Restart=on-failure` never triggers. Even worse, `bus.get_object(...)` (`L63`, and `L51` in `arm_idle_watch()`) is outside `try:`.
2. **Idle watch leak (`L74–78` + `deck/src/idle-manager.c:91–107`):** `deck`'s `idle_notification_idled_cb()` emits `WatchFired` without removing the idle watch from `self->watches` (unlike `idle_notification_resumed_cb()`, which calls `watch_remove(watch)` at line `127`). `mb014-screen-blank.py` overwrites `my_watch = 0` without calling `RemoveWatch`, leaking an `ext_idle_notification_v1` object and `g_bus_watch_name_on_connection` watcher inside `deck` on every cycle.
3. **Single-point-of-failure unblank path (`L79–83`):** `set_active(False)` is reachable *only* from `elif handle == resume_watch:`. There is no `org.gnome.ScreenSaver.ActiveChanged` listener (to resync after an external wake), no `SIGTERM`/`SIGINT` unblank handler, no `SIGUSR1` manual unblank hook, and no `NameOwnerChanged` / disconnection exit (if `deck` restarts under a new `dbus-run-session` address, the daemon stays connected to the dead bus forever).
4. **Stale proxy cache (`L19–34`) and dead code (`L36–46`):** `get_screensaver()` never clears the cached `screensaver` proxy on `DBusException`. `on_idle()` and `on_watch_fired()` are unused dead code.
5. **Silent empty-env bug in `/usr/local/bin/mb014-screen-blank.sh:5`:** `export DBUS_SESSION_BUS_ADDRESS=$(...)` exports an empty string when `/proc/$DECK_PID/environ` is unreadable or lacks the key, causing Python to fall back to X11 autolaunch (`Unable to autolaunch a dbus-daemon without a $DISPLAY for X11` seen at `18:18:28` and `18:18:39`).

#### Hypotheses for why `WatchFired` never led to `SetActive(false)` (root journal required to distinguish H1 vs H2)

- **H1 — `AddUserActiveWatch()` (or `get_object()` on `L63`) failed at `2026-12-21T18:20:49Z`:** hits Defect 1, leaving `my_watch == 0` and `resume_watch == 0` with `PID 622290` sleeping indefinitely (`145` voluntary context switches in `7d18h`). Root journal would show `AddUserActiveWatch failed:` or a GLib callback traceback.
- **H2 — `AddUserActiveWatch()` succeeded, but `ext_idle_notification_v1.resumed` never fired:** `deck`'s `active_watch_new()` (`src/idle-manager.c:202–212`) registers `ext_idle_notifier_v1_get_idle_notification(idle_manager, 0, wl_seat)`. `keel` (`wlroots 0.20.2`, `types/wlr_idle_notify_v1.c`) only emits `resumed` when `wlr_idle_notifier_v1_notify_activity()` runs on `wl_seat`. During an unattended SSH soak with no user input, `resumed` never fires — and because `SetActive(True)` ran before `AddUserActiveWatch()` (`L76` before `L78`), an edge case where `0 ms` notification is created after output power-down could likewise fail to produce an `idled -> resumed` transition. Root journal would show `armed resume watch <N>` with no `activity -> unblank`.
- **H3 — `deck` state desync / bypassed watch state:** `deck`'s `handle_set_active()` (`src/screen-saver-manager.c:160–176`) returns early when `self->active == active` (`L164`), while `self->active` updates only inside `on_primary_monitor_power_mode_changed()` (`L855`). `deck` also lacks a logind session (`No session for pid 489`, `NoSuchSession: No session '1' known` in `/tmp/deck.log`). Meanwhile `objdump` confirms the installed `/usr/libexec/deck` already includes both `06dc1b1` (`on_power_button_pressed` at `0x762cc`, which wakes powered-off outputs even when `self->active == FALSE`) and `1bf20ef` (`on_primary_monitor_power_mode_changed` calling `phosh_idle_manager_reset_timers` at `0x771ac`). Any external wake (e.g. power key or direct D-Bus `SetActive false`) bypasses `mb014-screen-blank.py`'s watch state completely because it does not listen for `ActiveChanged`.
- **44.7 s initial blank gap (`18:20:05` -> `18:20:49.93`):** consistent with `wl_seat` already holding ~`255 s` of idle time when `AddIdleWatch(300000)` was registered at `18:20:05`.

#### Ruled out by direct verification

- `dbus.UInt32` vs Python `int` equality mismatch: `dbus.UInt32(1) == 1` is `True`.
- Watch ID `0` collision: `get_next_dbus_watch_serial()` (`src/idle-manager.c:61–66`, disassembly `0x5de80–0x5de90`) initializes `serial = 1` and calls `g_atomic_int_inc(&serial)`, returning `2, 3, ...`.
- `WatchFired` interface/path/signature mismatch: `idle_notification_resumed_cb()` emits `org.gnome.Mutter.IdleMonitor.WatchFired` on `/org/gnome/Mutter/IdleMonitor/Core` with signature `(u)` (unicast to `watch->dbus_name`), matching `add_signal_receiver()` (`L90–93`).

---

## (b) Minimal Fixed Blank-Only Script (Root-Gated Proposal — NOT EXECUTED)

> **Design scope:** Blank after 5-min idle (`DELAY_MS = 300000`) via `org.gnome.ScreenSaver.SetActive(true)` only; reliable unblank via `AddUserActiveWatch()`, `ActiveChanged` reconciliation, `SIGUSR1` local recovery, and `SIGTERM`/`SIGINT` cleanup. **No suspend. No lock screen. No re-lock. No `/dev/input/event2` (touch is closed).** Deliberately does **not** grab `/dev/input/event0` (`pm8941_pwrkey`), because `/usr/libexec/deck` already handles `XF86PowerOff` natively in `on_power_button_pressed()` (`0x762cc`).
>
> **Note on bring-up default:** `status-details.md` (`2026-12-28 #28`) recommends **Option A** (`systemctl mask --now mb014-screen-blank.service`) during bring-up because it eliminates idle-blank risk entirely while keeping `idle-delay=uint32 0`, `idle-activation-enabled=false`, and `deck --unlocked`. Use **Option B** (deploy the fixed script below) only if 5-minute idle blanking is desired for OLED burn-in/power saving.

### Proposed `/usr/local/bin/mb014-screen-blank.py` (`0755 root:root`, NOT installed)

```python
#!/usr/bin/env python3
"""Blank the screen (deck screensaver) after 5 min idle; never suspend or lock.

Watches deck's org.gnome.Mutter.IdleMonitor and toggles org.gnome.ScreenSaver
SetActive(true/false) only. No suspend, no lock screen (deck runs --unlocked),
no touch device access.
"""
import signal
import sys

import dbus
from dbus.mainloop.glib import DBusGMainLoop
from gi.repository import GLib

DELAY_MS = 300000  # 5 minutes
RETRY_S = 10

SS_BUS = "org.gnome.ScreenSaver"
SS_PATH = "/org/gnome/ScreenSaver"
MON_BUS = "org.gnome.Mutter.IdleMonitor"
MON_PATH = "/org/gnome/Mutter/IdleMonitor/Core"


class BlankDaemon:
    def __init__(self, bus, loop):
        self.bus = bus
        self.loop = loop
        self.idle_watch = 0
        self.resume_watch = 0
        self.retry_id = 0
        self.exit_code = 0
        self._ss = None
        self._mon = None

    def _screensaver(self):
        if self._ss is None:
            self._ss = dbus.Interface(
                self.bus.get_object(SS_BUS, SS_PATH), SS_BUS
            )
        return self._ss

    def _monitor(self):
        if self._mon is None:
            self._mon = dbus.Interface(
                self.bus.get_object(MON_BUS, MON_PATH), MON_BUS
            )
        return self._mon

    def _cancel_retry(self):
        if self.retry_id:
            GLib.source_remove(self.retry_id)
            self.retry_id = 0

    def _schedule_retry(self):
        if self.retry_id:
            return
        self.retry_id = GLib.timeout_add_seconds(RETRY_S, self._on_retry)

    def _on_retry(self):
        self.retry_id = 0
        self.reconcile()
        return GLib.SOURCE_REMOVE

    def _remove_watch(self, attr):
        handle = getattr(self, attr)
        if not handle:
            return
        setattr(self, attr, 0)
        try:
            self._monitor().RemoveWatch(dbus.UInt32(handle))
        except dbus.DBusException as e:
            self._mon = None
            print("RemoveWatch(%d) failed: %s" % (handle, e), flush=True)

    def _get_active(self):
        try:
            return bool(self._screensaver().GetActive())
        except dbus.DBusException as e:
            self._ss = None
            print("GetActive failed: %s" % e, flush=True)
            return None

    def _set_active(self, active):
        try:
            self._screensaver().SetActive(dbus.Boolean(active))
            print("SetActive(%s) ok" % bool(active), flush=True)
            return True
        except dbus.DBusException as e:
            self._ss = None
            print("SetActive(%s) failed: %s" % (bool(active), e), flush=True)
            return False

    def _arm_idle(self):
        if self.idle_watch:
            return True
        try:
            self.idle_watch = int(
                self._monitor().AddIdleWatch(dbus.UInt64(DELAY_MS))
            )
        except dbus.DBusException as e:
            self._mon = None
            print("AddIdleWatch failed: %s" % e, flush=True)
            return False
        print("armed idle watch %d (%ds)" % (self.idle_watch, DELAY_MS // 1000), flush=True)
        return True

    def _arm_resume(self):
        if self.resume_watch:
            return True
        try:
            self.resume_watch = int(self._monitor().AddUserActiveWatch())
        except dbus.DBusException as e:
            self._mon = None
            print("AddUserActiveWatch failed: %s" % e, flush=True)
            return False
        print("armed resume watch %d" % self.resume_watch, flush=True)
        return True

    def reconcile(self):
        active = self._get_active()
        if active is None:
            self._schedule_retry()
            return
        if active:
            self._remove_watch("idle_watch")
            if not self._arm_resume():
                # Never leave the panel blank without a live resume watch.
                print("resume watch unavailable while blank -> unblank", flush=True)
                if self._set_active(False):
                    if not self._arm_idle():
                        self._schedule_retry()
                else:
                    self._schedule_retry()
        else:
            self._remove_watch("resume_watch")
            if not self._arm_idle():
                self._schedule_retry()

    def unblank_and_rearm(self, reason):
        print("%s -> unblank" % reason, flush=True)
        self._cancel_retry()
        self._remove_watch("resume_watch")
        ok = self._set_active(False)
        if not ok or not self._arm_idle():
            self._schedule_retry()

    def on_watch_fired(self, handle):
        handle = int(handle)
        if self.idle_watch and handle == self.idle_watch:
            print("idle -> blank", flush=True)
            self._cancel_retry()
            self._remove_watch("idle_watch")
            # Arm-before-blank: never call SetActive(True) without a resume watch.
            if not self._arm_resume():
                print("skipping blank: AddUserActiveWatch failed", flush=True)
                self._schedule_retry()
                return
            if not self._set_active(True):
                self._remove_watch("resume_watch")
                self._schedule_retry()
        elif self.resume_watch and handle == self.resume_watch:
            # deck removes active watches on emit; drop local handle without RPC.
            self.resume_watch = 0
            self.unblank_and_rearm("activity")

    def on_active_changed(self, active):
        if bool(active):
            self._remove_watch("idle_watch")
            if not self._arm_resume():
                print("external blank with no resume watch -> unblank", flush=True)
                if not self._set_active(False):
                    self._schedule_retry()
        else:
            self._cancel_retry()
            self._remove_watch("resume_watch")
            if not self._arm_idle():
                self._schedule_retry()

    def on_name_owner_changed(self, name, old_owner, new_owner):
        if name in (SS_BUS, MON_BUS) and not new_owner:
            print("bus owner lost for %s; exiting for restart" % name, flush=True)
            self.exit_code = 1
            self.loop.quit()

    def on_disconnected(self, _conn=None):
        print("session bus disconnected; exiting for restart", flush=True)
        self.exit_code = 1
        self.loop.quit()

    def on_usr1(self):
        self.unblank_and_rearm("SIGUSR1")
        return GLib.SOURCE_CONTINUE

    def on_stop(self):
        print("stopping -> unblank and clean up", flush=True)
        self._cancel_retry()
        self._remove_watch("idle_watch")
        self._remove_watch("resume_watch")
        self._set_active(False)
        self.exit_code = 0
        self.loop.quit()
        return GLib.SOURCE_REMOVE


def main():
    DBusGMainLoop(set_as_default=True)
    bus = dbus.SessionBus()
    loop = GLib.MainLoop()
    daemon = BlankDaemon(bus, loop)

    bus.call_on_disconnection(daemon.on_disconnected)
    bus.add_signal_receiver(
        daemon.on_watch_fired,
        signal_name="WatchFired",
        dbus_interface=MON_BUS,
        bus_name=MON_BUS,
        path=MON_PATH,
    )
    bus.add_signal_receiver(
        daemon.on_active_changed,
        signal_name="ActiveChanged",
        dbus_interface=SS_BUS,
        bus_name=SS_BUS,
        path=SS_PATH,
    )
    bus.add_signal_receiver(
        daemon.on_name_owner_changed,
        signal_name="NameOwnerChanged",
        dbus_interface="org.freedesktop.DBus",
        path="/org/freedesktop/DBus",
    )

    GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGUSR1, daemon.on_usr1)
    GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGTERM, daemon.on_stop)
    GLib.unix_signal_add(GLib.PRIORITY_DEFAULT, signal.SIGINT, daemon.on_stop)

    daemon.reconcile()
    loop.run()
    return daemon.exit_code


if __name__ == "__main__":
    sys.exit(main())
```

### Companion hardened `/usr/local/bin/mb014-screen-blank.sh` (`0755 root:root`, NOT installed)

```sh
#!/bin/sh
set -eu
DECK_PID=$(pgrep -x deck | head -n 1 || true)
[ -n "$DECK_PID" ] || { echo "deck not running" >&2; exit 1; }
DBUS_SESSION_BUS_ADDRESS=$(tr '\0' '\n' < "/proc/$DECK_PID/environ" | sed -n 's/^DBUS_SESSION_BUS_ADDRESS=//p' | head -n 1)
[ -n "$DBUS_SESSION_BUS_ADDRESS" ] || { echo "DBUS_SESSION_BUS_ADDRESS missing for deck PID $DECK_PID" >&2; exit 1; }
export DBUS_SESSION_BUS_ADDRESS
export LD_LIBRARY_PATH=/opt/omnipha/wayland-1.24/lib/aarch64-linux-gnu
exec /usr/bin/python3 /usr/local/bin/mb014-screen-blank.py
```

### Host-only offline check performed (NOT tested on `deck`'s live bus)

- `python3 -m py_compile` on the proposed script: `rc=0`.
- `sh -n` on the proposed wrapper: `rc=0`.
- In-memory mock unit tests (`9/9 PASS`, zero D-Bus/system side effects): happy blank/unblank cycle (`RemoveWatch` -> `AddUserActiveWatch` -> `SetActive(True)` -> `WatchFired` -> `SetActive(False)` -> `AddIdleWatch`), arm-before-blank skipping `SetActive(True)` on `AddUserActiveWatch` error, cleanup on `SetActive(True)` error, startup-while-blank auto-unblank if `AddUserActiveWatch` fails, external `ActiveChanged(False)` sync, `SIGUSR1` unblank + `SIGTERM` clean unblank/exit, `NameOwnerChanged` owner-loss & disconnect non-zero exit, `get_object` exception handling, and duplicate-watch prevention / proxy reset on `GetActive` error.

### Root deploy steps (NOT EXECUTED)

> **NOT EXECUTED — root-gated.** Choose **Option A** (recommended bring-up default) **or** **Option B** (fixed 5-min idle blank-only daemon). Neither modifies lock-screen settings, `deck --unlocked`, masked sleep/suspend targets, or USB NCM.

#### First, inspect root journal before changing anything (NOT EXECUTED)

```sh
# Run as root (NOT EXECUTED)
journalctl -u mb014-screen-blank.service --since "2026-12-21 18:19:00" --no-pager -o short-iso
```

#### Option A — Mask the unit (recommended bring-up default; matches `2026-12-28 #28`) (NOT EXECUTED)

```sh
# Run as root (NOT EXECUTED)
systemctl mask --now mb014-screen-blank.service
# If card1-DSI-1 is Off at that instant, unblank once via deck's bus (see status-details.md 2026-12-28 #28).
```

#### Option B — Install the fixed blank-only daemon and restart (NOT EXECUTED)

```sh
# Run as root (NOT EXECUTED)
set -eu

# 1. Back up originals (exact pre-change copies for rollback).
cp -a /usr/local/bin/mb014-screen-blank.py /usr/local/bin/mb014-screen-blank.py.orig-20261229
cp -a /usr/local/bin/mb014-screen-blank.sh /usr/local/bin/mb014-screen-blank.sh.orig-20261229

# 2. Install fixed scripts from the reviewed copy (owner root:root, mode 0755).
install -o root -g root -m 0755 /path/to/reviewed/mb014-screen-blank.py /usr/local/bin/mb014-screen-blank.py
install -o root -g root -m 0755 /path/to/reviewed/mb014-screen-blank.sh /usr/local/bin/mb014-screen-blank.sh
python3 -m py_compile /usr/local/bin/mb014-screen-blank.py
sh -n /usr/local/bin/mb014-screen-blank.sh

# 3. Ensure unit is unmasked/enabled and restart it (does not restart omnipha-ui/deck/keel).
systemctl unmask mb014-screen-blank.service
systemctl restart mb014-screen-blank.service
```

#### Post-deploy verification commands (NOT EXECUTED; no touch tests)

```sh
# Run as root (NOT EXECUTED)
# 1. Confirm daemon health and armed idle watch (expect "armed idle watch <N> (300s)").
systemctl status mb014-screen-blank.service --no-pager -l
journalctl -u mb014-screen-blank.service -n 30 --no-pager -o short-iso

# 2. Read-only panel and lock-screen invariants.
for f in /sys/class/drm/card1-DSI-1/dpms /sys/class/drm/card1-DSI-1/enabled \
         /sys/class/backlight/ae94000.dsi.0/bl_power \
         /sys/class/backlight/ae94000.dsi.0/actual_brightness; do
    printf '%s=' "$f"; cat "$f"
done
# Verify lock screen stays disabled and sleep/suspend stay masked:
readlink -f /etc/systemd/system/sleep.target /etc/systemd/system/suspend.target \
            /etc/systemd/system/hibernate.target /etc/systemd/system/hybrid-sleep.target
ps -o pid,args -p "$(pgrep -x deck | head -n 1)"

# 3. Option B only: test local recovery unblank trigger (SIGUSR1) after a 5-min idle blank
#    (no touch test; alternatively test physical pm8941_pwrkey wake):
systemctl kill -s USR1 mb014-screen-blank.service
sleep 1
cat /sys/class/drm/card1-DSI-1/dpms /sys/class/backlight/ae94000.dsi.0/bl_power
journalctl -u mb014-screen-blank.service -n 20 --no-pager -o short-iso
```

---

## (c) Rollback Steps (NOT EXECUTED)

### Rollback Option A (if `mb014-screen-blank.service` was masked) (NOT EXECUTED)

```sh
# Run as root (NOT EXECUTED)
systemctl unmask mb014-screen-blank.service
systemctl enable --now mb014-screen-blank.service
```

### Rollback Option B (restore backed-up scripts, or disable immediately) (NOT EXECUTED)

```sh
# Run as root (NOT EXECUTED)
set -eu

# Fast safety fallback if the fixed daemon misbehaves: stop+mask so the panel stays awake.
# systemctl mask --now mb014-screen-blank.service

# Restore original scripts (SHA-256: .py=44b99c8a...73e6, .sh=2299a073...7cd3).
systemctl stop mb014-screen-blank.service
cp -a /usr/local/bin/mb014-screen-blank.py.orig-20261229 /usr/local/bin/mb014-screen-blank.py
cp -a /usr/local/bin/mb014-screen-blank.sh.orig-20261229 /usr/local/bin/mb014-screen-blank.sh
sha256sum /usr/local/bin/mb014-screen-blank.py /usr/local/bin/mb014-screen-blank.sh

# Only restart the original if intentionally reverting to the pre-fix daemon;
# otherwise keep it masked and unblank once via deck's session bus:
DECK_PID="$(pgrep -x deck | head -n 1)"
DBUS_ADDR="$(tr '\0' '\n' < "/proc/${DECK_PID}/environ" | sed -n 's/^DBUS_SESSION_BUS_ADDRESS=//p' | head -n 1)"
DBUS_SESSION_BUS_ADDRESS="$DBUS_ADDR" gdbus call --session \
    --dest org.gnome.ScreenSaver \
    --object-path /org/gnome/ScreenSaver \
    --method org.gnome.ScreenSaver.SetActive false
```
