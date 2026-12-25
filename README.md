# OpenVPN 2.7.10 for 32-bit OS/2, built with Open Watcom

An unofficial port of the OpenVPN client/server to OS/2 (Warp 4.5x, eComStation, ArcaOS),
cross-compiled from Windows with Open Watcom C 2.0.

**Status: not yet run on OS/2.** See "What has been tested".

## Layout

| Path | Contents |
|---|---|
| `openvpn/` | OpenVPN v2.7.10, with the changes in `patches/openvpn-2.7.10-os2.patch` applied |
| `mbedtls/` | Mbed TLS v3.6.8, with `patches/mbedtls-3.6.8-os2.patch` applied |
| `os2/` | The OS/2 layer: sockets, name lookup, signals, processes, TAP client, entropy |
| `makefile`, `build.cmd` | Build with `build.cmd`; clean with `build.cmd clean` |
| `openvpn.exe` | The result: 32-bit LX executable |

## Requirements on OS/2

- TCP/IP 4.1 or later (`TCPIP32.DLL`), and `ifconfig.exe` and `route.exe` on the `PATH`.
- The OpenVPN TAP driver (`OVPNET$`), installed through MPTS. It is a separate package,
  distributed with the older OS/2 builds of OpenVPN, and is not included here.
- A Pentium or later CPU.

## Limits

- `dev tap` only. The driver has no layer 3 mode, so `dev tun` servers do not work.
- `dev-node lanN` is required and names the interface bound to the TAP driver.
- IPv4 transport only; the OS/2 stack has no IPv6.
- No plugins, PKCS#11, LZO/LZ4, `--multihome`, `--port-share`, `--user`/`--group` or `--daemon`.
  Use `detach openvpn ...` in place of `--daemon`.
- Script arguments containing `"` or `%` are refused for `.cmd` scripts, because CMD.EXE cannot
  quote them safely.
- Ctrl-C and Ctrl-Break shut down cleanly.

## Random numbers

OS/2 has no system random generator. `os2/mbedtls_os2.c` combines RDRAND, a `/dev/urandom$` or
`/dev/random$` driver if installed, and CPU timing jitter. On a CPU without RDRAND and with no
random driver, keys rest on timing jitter alone, which has not been measured on OS/2. Generate
long-lived keys on another system in that case.

## What has been tested

OS/2 itself was not available, so the compiled OS/2 object files were linked, unchanged, with
`tests/shim_nt.c`, which maps the OS/2 socket and `Dos*` calls to Windows. That build passes:

- OpenVPN's `--test-crypto`, and key generation
- Tunnels between two instances (`--dev null`): UDP with TLS 1.3, TCP with TLS 1.3, UDP with TLS 1.2
- Certificate checks, key renegotiation, and script arguments with spaces and `&`

Separately, the 29 mbedTLS self-tests that were run pass with the same compiler options.

**Not tested, because it needs a real OS/2 system:** loading `openvpn.exe`, the TAP driver and
moving actual network traffic, `ifconfig`/`route` calls, default gateway detection, host name
lookup, Ctrl-C handling, and the quality of the timing-based entropy.

The TAP device name and IOCTLs follow the published OS/2 patch for OpenVPN 2.2.2
(http://smedley.id.au/tmp/openvpn-2.2.2.diff).

## Licence

OpenVPN is GPL v2 (`openvpn/COPYING`); Mbed TLS is Apache 2.0 or GPL v2 or later
(`mbedtls/LICENSE`).
