# OpenVPN 2.7.10 for 32-bit OS/2, built with Open Watcom

An unofficial port of the OpenVPN client/server to OS/2 (Warp 4.5x, eComStation, ArcaOS),
cross-compiled from Windows with Open Watcom C 2.0.

**Status: works on ArcaOS 5 in VirtualBox**: self-test, `dev tap` and `dev tun`. Not yet run on
Warp 4.5x, eComStation or real hardware. See "What has been tested".

## Layout

| Path | Contents |
|---|---|
| `openvpn/` | OpenVPN v2.7.10, with `patches/openvpn-2.7.10-fixes.patch` and then `patches/openvpn-2.7.10-os2.patch` applied |
| `mbedtls/` | Mbed TLS v3.6.8, with `patches/mbedtls-3.6.8-fixes.patch` and then `patches/mbedtls-3.6.8-os2.patch` applied |
| `os2/` | The OS/2 layer: sockets, name lookup, signals, processes, plug-ins, TAP client, entropy |
| `driver/` | The virtual network driver, with a test of its logic that runs on Windows |
| `lzo/`, `lz4/` | The needed parts of LZO 2.10 and LZ4 1.10.0, unchanged |
| `testkit/manual.txt` | User's manual: installing, configuring, solving problems |
| `testkit/dns-updown.cmd` | Uses the VPN's DNS servers while connected (`dns-updown force`) |
| `testkit/`, `mkkit.ps1` | Test checklist, script and configurations; packs `dist/ovpnos2.zip` |
| `makefile`, `build.cmd` | Build with `build.cmd`; clean with `build.cmd clean`. Changed headers are tracked; clean first after removing a header or changing compiler options |
| `openvpn.exe`, `ovpntap.os2` | The results: 32-bit LX program and 16-bit driver |

## Requirements on OS/2

- TCP/IP 4.1 or later (`TCPIP32.DLL`), and `ifconfig.exe` and `route.exe` on the `PATH`.
- A virtual network driver for the tunnel, installed through MPTS: `ovpntap.os2` from this
  repository, or the older `OPENVPN.SYS` (see "The driver"). Not needed with `dev null`.
- A Pentium or later CPU.

## The driver

`ovpntap.os2` is an NDIS 2 network driver written for this port. It has
been used on ArcaOS 5 in VirtualBox only. It runs in the kernel, so a bug can stop the system
from booting: try it on a test system first, and see `testkit/checklst.txt` for how to install and disable it.

It has the interface of the 2006 "OpenVPN Virtual Net Driver" by Pavel Shtemenko (`OPENVPN.SYS`,
device `OVPNET$`), whose source was never published and whose terms do not clearly allow
redistribution. That driver is in `OpenVPN_4-00.zip` at http://hobbesarchive.com. `openvpn.exe`
should work with either; install only one. The NDIS framework follows
[nveth](https://github.com/OS2World/DRV-NVeth) by nickk (GPL v2 or later).

## How features work on OS/2

- **`dev tun`**: the adapter is always Ethernet, so `os2/tun_eth.c` adds and removes the Ethernet
  header and answers ARP requests for every address except our own. IPv4 only. With `topology
  net30` or `p2p`, the interface gets the smallest netmask that covers both ends.
- **`dev-node lanN`**: optional with `ovpntap.os2`, required with `OPENVPN.SYS`. The interface is
  found by its address or, before its first use after a boot, by the order of `Bindings` in
  `\IBMCOM\PROTOCOL.INI`.
- **`--daemon`**: there is no `fork()`, so the program starts itself again in the background with
  the same command line. Use `--log`, and take passwords from files or the management interface:
  the background copy cannot ask.
- **`--port-share`**: the proxy is a second `openvpn.exe` process.
- **`--multihome`**: servers only. Listens on each local address with its own socket, using the
  addresses present at startup, except that of the tunnel's own adapter. `same-interface` has no effect.
- **`--plugin`**: a 32-bit OS/2 DLL that exports the usual functions with the `__cdecl`
  convention. With Open Watcom, compile with
  `wcl386 -bt=os2 -bd -za99 -ecc -dENABLE_CRYPTO_MBEDTLS -l=os2v2_dll -i=os2\include -i=mbedtls\include`.
  The bundled auth-pam and down-root plug-ins are Unix-only.
- **`comp-lzo`, `compress lz4`**: like every OpenVPN 2.7, it can receive compressed packets but
  never sends any.
- Ctrl-C and Ctrl-Break shut down cleanly.

## Remaining limits

- No IPv6, inside or outside the tunnel: the OS/2 TCP/IP stack has none.
- No `--user`, `--group` or `--chroot`: OS/2 is a single-user system without them.
- No PKCS#11 smart cards: it needs pkcs11-helper and a token driver, and no OS/2 token driver is
  known.
- OpenVPN's environment variables have names in capitals for `.cmd` scripts, since CMD.EXE and REXX
  find no others.
- Script arguments containing `"` or `%` are refused for `.cmd` scripts. They can come from the
  other side (certificate names), and CMD.EXE has no safe way to quote them. Programs that are not
  `.cmd` files, such as `perl.exe script.pl`, get them unchanged.

## Random numbers

OS/2 has no system random generator. `os2/mbedtls_os2.c` combines RDRAND, a `/dev/urandom$` or
`/dev/random$` driver if installed, and CPU timing jitter. On a CPU without RDRAND and with no
random driver, keys rest on timing jitter alone.

Measured on ArcaOS 5 in VirtualBox (2026-12-25), before hashing, with our own program after NIST SP
800-90B (six of its estimators, not the official tool): at least 4.3 bits of min-entropy per timer
reading, where 0.031 are needed. With RDRAND switched off in a test copy, 20 polls of 20 worked, about
1 second each. The host CPU is modern and VirtualBox adds timing noise, so an older real CPU can give
much less. Until that is measured, generate long-lived keys on another system in that case.

## Fixes added to the releases

OpenVPN 2.7.10 and Mbed TLS 3.6.8 were the newest releases of their lines on 2026-12-25. The `-fixes.patch`
files hold later fixes from their `release/2.7` and `mbedtls-3.6` branches, unchanged. Drop them when
moving to a release that includes them.

| Commit | Fix |
|---|---|
| OpenVPN `c6d12676` | Outgoing control packets no longer point into memory that may be freed |
| OpenVPN `3976920a` | A `crl-verify` file after a `crl-verify` directory is used, not ignored |
| OpenVPN `4b03ad4e` | An invalid `remote-cert-ku` is an error, not ignored |
| OpenVPN `82718af7` | `hand-window 0` is refused |
| OpenVPN `252710d5` | A cut-off key message is refused |
| OpenVPN `7f6b6c0a` | The password is not left in the environment after a plug-in error |
| OpenVPN `5606dcbf` | Port names such as `https` work through a SOCKS proxy |
| Mbed TLS `73ed04a7`, `f83aab70` | Private key data is erased from memory after use |

## What has been tested

On ArcaOS 5 in VirtualBox (2026-12-25), with the driver installed by hand unless noted:

- `testkit/selftest.cmd`: `--test-crypto`, key generation, gateway detection, and a TLS 1.3 tunnel
  between two instances with key renegotiation
- `dev tap` and `dev tun` (net30): ping up to 6000 bytes in both directions without loss, a 3 MB file
  copied both ways and compared, and reconnecting without a reboot. The other end was this port built
  for Windows, with a Linux TCP/IP stack behind it.
- A long transfer over `dev tap` with the same kind of peer: 80 MB in 20 MB files (down, up, then both
  ways at once), all identical, 410 to 460 KB/s one way, with a key change every 60 seconds. Also 9,000
  numbered UDP packets of 16 to 1472 bytes each way at 150 per second: none missing, damaged,
  duplicated or out of order. When the sender instead sent over 100 packets at once after a pause, some
  were lost on the way to OS/2: 139 of 9,000 in the run that was traced, 86 of them in the peer's
  64-frame queue and 53 between the peer and `openvpn.exe` on OS/2.
- Installing the driver through MPTS from the unpacked kit, in a copy of the virtual machine that never
  had it: the driver loads with the adapter address typed in MPTS, the real card stays `lan0`, and the
  `dev tap` and `dev tun` tests above pass again. Removing the adapter in MPTS leaves no trace of it in
  `CONFIG.SYS` and `PROTOCOL.INI`.
- `dev tap` to an unmodified OpenVPN 2.6.19 server (Ubuntu 24.04, OpenSSL 3.0.13, in WSL): address
  pushed by the server, ping up to 6000 bytes in both directions without loss, 20 MB files down and up
  identical at 400 to 480 KB/s with a key change every 60 seconds, and reconnecting. Of 9,000 numbered
  UDP packets each way, none were lost to OS/2; 6 and 30 were lost from OS/2 in two runs. The 30 were
  all large enough to be fragmented, and fragments were also lost on that route without the tunnel.
- A `dev tap` server that restarts with a new hardware address, with and without `--persist-tun`: the
  old ARP entry is removed on connecting (tested with the Windows build as the server)
- `up`, `down`, `tls-verify` and `dns-updown` scripts (`CMD.EXE` and 4OS2), also with certificate names
  that contain commands
- `dev tun` (subnet) to an OpenVPN server on the Internet, with pushed routes for all traffic and
  `dns-updown.cmd`: pings, name lookups and a web page work, and disconnecting removes the routes and
  restores `RESOLV2`
- `remote` with a name from DNS and with `localhost`; an unknown name gives an error
- `--daemon` with `--cd` and relative paths, stopped through the management interface; Ctrl-Break
- `--plugin` with two DLLs (v1 and v3 interface, right and wrong password), `--multihome` with clients
  on two addresses, and `--port-share` with six web downloads at once beside a VPN client over TCP
- The added fixes, with the previous program as the control: bad `hand-window` and `remote-cert-ku` values
  are refused, a revoked certificate is refused when `crl-verify` is given as a directory and then a file
  (it was accepted before), and the right port reaches a SOCKS proxy. Tunnels with the previous version,
  and 8 MB each way over `dev tap` with a key change every 8 seconds, work. The cut-off message, the
  password after a plug-in error and the erasing of key data were not tested separately.

On Windows, the compiled OS/2 object files were linked, unchanged, with
`tests/shim_nt.c`, which maps the OS/2 socket and `Dos*` calls to Windows and imitates the TAP
device with a small IP stack behind it. That build passes:

- OpenVPN's `--test-crypto`, and key generation
- Tunnels between two instances (`--dev null`): UDP with TLS 1.3, TCP with TLS 1.3, UDP with TLS 1.2
- Certificate checks, key renegotiation, and script arguments with spaces and `&`
- `dev tun` (subnet and point-to-point) and `dev tap` between two instances, with numbered packets
  of 20 to 1500 bytes checked at the other end
- `--plugin` with the `simple` sample (right and wrong password), `--multihome`, `--daemon`, and
  `--port-share` with six web downloads at once beside a VPN client
- LZO and LZ4: 20,000 round trips, and damaged data without overruns

The driver's logic passes 469 checks in `driver/taptest.c`, compiled for Windows with the kernel
services imitated (`wmake test` in `driver/`).

Separately, the 29 mbedTLS self-tests that were run pass with the same compiler options.

**Not tested on OS/2:** traffic in a TCP tunnel, proxies,
compressed packets, and real hardware, including the timing-based entropy on a CPU without RDRAND.

The TAP device name and IOCTLs follow the published OS/2 patch for OpenVPN 2.2.2
(http://smedley.id.au/tmp/openvpn-2.2.2.diff).

## Licence

OpenVPN is GPL v2 (`openvpn/COPYING`); Mbed TLS is Apache 2.0 or GPL v2 or later
(`mbedtls/LICENSE`); the driver and LZO are GPL v2 or later; LZ4 is BSD (`lz4/LICENSE`).
