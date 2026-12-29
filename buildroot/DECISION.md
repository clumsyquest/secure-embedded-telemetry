# Design decisions — Buildroot gateway image

Each entry records the context, the decision, the alternatives considered and the consequences. Status: **Accepted** unless stated otherwise.

Target: Raspberry Pi Zero 2 W (BCM2710A1, 4× Cortex-A53, 512 MB RAM). Two images built from the same br2-external: **dev** and **prod**.

---

## D01 — 64-bit (AArch64) userspace and kernel

- **Context:** the Cortex-A53 runs AArch64 or AArch32. `/proc/cpuinfo` shows no ARMv8 crypto extensions (`aes`, `pmull`, `sha1`, `sha2` absent).
- **Decision:** 64-bit, based on `raspberrypizero2w_64_defconfig`.
- **Alternatives:** 32-bit (smaller pointers, slightly less RAM usage).
- **Consequences:** follows the industry direction. No hardware AES gain either way: crypto runs in software.

## D02 — Bootlin external toolchain, bleeding-edge variant

- **Context:** systemd requires kernel headers ≥ 5.14. The default stable Bootlin toolchain ships 5.10 headers.
- **Decision:** `aarch64 glibc bleeding-edge 2026.08-1` (headers 6.12), with kernel 6.18 (headers ≤ running kernel).
- **Alternatives:** Buildroot internal toolchain (longer builds), stay on stable and keep BusyBox init.
- **Consequences:** a toolchain change requires a clean build (stale package stamps caused `__NR_epoll_pwait2 undeclared`).

## D03 — systemd instead of BusyBox init

- **Context:** reuse the units, journald and hardening practices from earlier milestones (J3/J4).
- **Decision:** `BR2_INIT_SYSTEMD`.
- **Alternatives:** BusyBox init (smaller, simpler).
- **Consequences:** larger image, but dependency ordering, `StateDirectory`, presets, drop-ins and journald are available.

## D04 — Dropbear, public-key authentication only

- **Context:** remote access is needed, and the device is resource-constrained.
- **Decision:** Dropbear with `DROPBEAR_ARGS="-s -w"`: no password authentication, no root login. Single dedicated user `clumsyquest`, with the key in `authorized_keys` via the overlay.
- **Alternatives:** OpenSSH (more features, bigger footprint).
- **Consequences:** verified in logs (`Pubkey auth succeeded`, `root login rejected`). Possible future step: remove unneeded features at compile time.

## D05 — Everything built from a br2-external, no manual changes on the target

- **Decision:** configs, overlays, users table, genimage template and application packages (`udp_server`, `flask_project`) live in `buildroot/` of the project repository. The image is fully reproducible from the repository.
- **Consequences:** Buildroot's own tree is never modified. Board files that need changes (`post-image.sh`, `genimage.cfg.in`) are copied into `board/custom/`.

## D06 — One dedicated system user per service

- **Decision:** `telemetry` runs the gateway and `dashboard` runs Flask. Both have no shell (`/bin/false`), a locked password (`!`) and no SSH access.
- **Rationale:** Flask is web-facing and therefore the most likely entry point. Compromising it must not grant write access to the gateway or its data.

## D07 — Separate dev and prod images

- **Decision:** two defconfigs. Dev keeps the serial console, a root password for it, and a writable rootfs. Prod removes every local console and makes the rootfs read-only.
- **Prod measures:** no `console=` in `cmdline-prod.txt`; `enable_uart=0` and `dtoverlay=disable-bt` in the prod `config.txt`; `getty@.service` disabled by preset; `serial-getty@ttyAMA0.service` masked; `BR2_TARGET_ENABLE_ROOT_LOGIN` disabled (root locked).
- **Evidence:** `/sys/class/bluetooth` absent, active console `tty0`, no `serial-getty` unit, `/dev/ttyAMA0` absent.
- **Residual risk:** `/dev/ttyS0` (mini-UART, `root:dialout`) still exists. Low risk, accepted.

## D08 — nftables loaded before the network, fail-closed

- **Decision:** a custom `nftables.service` (oneshot, `DefaultDependencies=no`, `Before=network-pre.target`) loads `/etc/nftables.conf`: default `input drop`; allow loopback, established/related, ICMP/ICMPv6, TCP 22, UDP 3333, TCP 5000; `forward drop`.
- **Rationale:** no window where the network is up without rules. If loading fails, the network stays closed rather than open.
- **Evidence:** TCP 22 and 5000 reachable, TCP 8080 refused.

## D09 — systemd-resolved LLMNR/mDNS listeners kept

- **Context:** resolved listens on 5353 (mDNS) and 5355 (LLMNR) on all interfaces.
- **Decision:** leave them; the firewall blocks them.
- **Alternative:** a resolved drop-in that disables both (defense in depth). Can be revisited.

## D10 — Read-only rootfs in prod, persistent data partition on `/var`

- **Context:** prod has no clean shutdown path for an operator, and power cuts can corrupt a writable rootfs.
- **Decision:** a third partition (`p3`, ext4, label `data`, 256 MB) created by genimage and mounted on `/var` (`rw,noatime,nosuid,nodev`). The prod root is mounted `ro`. In menuconfig (prod): remount-rw disabled, "/var management" set to *do nothing*.
- **Alternatives:** Buildroot's "factory + tmpfs" for `/var` (everything lost at each boot); overlayfs over tmpfs (same).
- **Consequences:** runtime writers identified with `find -xdev -mmin`: journald, `data.log`, timesyncd clock, Dropbear host key. `/var/run` and `/var/lock`, hidden by the mount, are recreated at boot by systemd-tmpfiles (`var.conf`, `legacy.conf`). ext4 was chosen over vfat for Unix ownership and permissions.
- **Limitation:** flashing `sdcard.img` also rewrites the data partition.

## D11 — Dropbear host key stored on the data partition

- **Context:** Buildroot links `/etc/dropbear` to `/var/run/dropbear`. On a read-only rootfs, the service script cannot replace the link, so the host key lives in RAM and changes at every boot.
- **Decision:** overlay symlink `/etc/dropbear -> /var/lib/dropbear`, plus a `dropbear.service` drop-in with `StateDirectory=dropbear` and `StateDirectoryMode=0700`.
- **Alternatives:** a pre-generated key in the overlay (private key inside the build tree and at risk of being committed).
- **Evidence:** no host key warning after reboot; the directory is unreadable by non-root users.
- **Limitation:** the key still changes after a full reflash (see D10). To be solved with an update mechanism that preserves the data partition (phase 6).

## D12 — Fixed machine-id in the prod image (temporary)

- **Context:** with `/etc` read-only, systemd mounts a RAM-backed `/etc/machine-id` with a new value at each boot. This created one journal directory per boot and can change the DHCP client identity. A symlink to `/var` cannot work: the machine-id is read before `/var` is mounted.
- **Decision:** a fixed 32-hex-digit machine-id in `rootfs-overlay-prod/etc/machine-id`.
- **Status:** **Temporary.**
- **Limitation:** every card flashed with this image shares the same identity, which is unacceptable for a fleet.
- **Planned replacement:** an initramfs that mounts the data partition early and provides a stable per-device machine-id (phase 6).

## D13 — Persistent, size-capped journal

- **Decision:** journald drop-in with `Storage=persistent` and `SystemMaxUse=50M`.
- **Rationale:** logs are needed for post-incident investigation, but must never fill the shared 256 MB data partition.

## D14 — Least-privilege access to telemetry data

- **Context:** the data directory was `755` and `data.log` `644`, so every local user could read the data.
- **Decision:** `dashboard` added to the `telemetry` group; gateway drop-in with `StateDirectoryMode=0750` and `UMask=0027`. Resulting modes: directory `750`, new files `640`. Owner `telemetry` reads and writes, `dashboard` reads only, others have no access.
- **Evidence:** `clumsyquest` gets "Permission denied" on the directory; `id dashboard` shows the `telemetry` group; the dashboard still displays live data.

## D15 — Hardening applied through drop-ins, not in the application repository

- **Decision:** permission and sandboxing settings (D11, D14) live in systemd drop-ins in the image overlay, not in the unit files shipped by the application packages.
- **Rationale:** the unit describes how the application runs; hardening is an integrator decision for this image. It also avoids a package version bump for image-level policy.

## D16 — Restricted sudo for administration

- **Context:** root is locked in prod, but an operator must be able to restart services and shut down cleanly.
- **Decision:** `clumsyquest` is in the `systemd-journal` group (read logs) and has a `sudoers.d` file with four exact commands, using full paths and `NOPASSWD`: restart the gateway, restart Flask, reboot, poweroff. The file is validated with `visudo -cf`.
- **Rationale:** reading needs no privilege escalation. Actions are limited to exact command lines, and editors, pagers or bare `systemctl` (shell escapes) are never allowed.
- **Evidence:** allowed commands succeed. Any other sudo command asks for a password that does not exist (`*`), so it can never succeed.
- **Consequence:** the SSH key is the only credential. Losing it means losing these rights, and nothing more.

## D17 — `noatime` on the data partition

- **Context:** atime was first kept (`relatime`) as a possible forensic clue.
- **Decision:** `noatime` in prod.
- **Rationale:** atime is weak evidence (trivially rewritten with `touch -a`), while the write traffic wears the SD card. Real forensic evidence is the journal. On the read-only root, atime is irrelevant.

## D18 — No storage encryption now; integrity checking in phase 6

- **Context:** with physical access, the SD card can be read and modified on a PC. Adding `init=/bin/sh` to `cmdline.txt` gives a root shell.
- **Decision:** no encryption at this stage. Integrity checking (signed boot chain, dm-verity) is planned for phase 6.
- **Limitation:** the Zero 2 W has **no hardware secure boot** (only Pi 4/5 have a ROM/OTP root of trust). A U-Boot-based verification chain is not anchored in hardware and can be bypassed by replacing the boot files. Phase 6 demonstrates the mechanism and documents this limit.

---

## Known issues

| Issue | Impact | Planned action |
|---|---|---|
| `data.log` has no size limit (~1 MB/day measured) | Can fill the data partition in a few months and block all writers | Rotation inside `udp_server` |
| Host key and data reset on full reflash | SSH host verification breaks after reflash | Update scheme preserving the data partition (phase 6) |
| Same machine-id on every prod card (D12) | Not suitable for a fleet | Initramfs (phase 6) |
| No hardware root of trust (D18) | Boot chain verification can be bypassed physically | Documented limitation |
| `/dev/ttyS0` present | Low residual physical risk | Accepted |
| Flask development server | Not intended for production | Replace with a production WSGI server if kept |
| Serial console hardware not working (0 V on TX) | Blind debugging of early boot | Re-solder header |
