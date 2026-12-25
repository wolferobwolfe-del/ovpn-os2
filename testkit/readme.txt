OpenVPN 2.7.10 for 32-bit OS/2 - test kit

TESTED ON ARCAOS 5 IN VIRTUALBOX ONLY.  Read CHECKLST.TXT before you install
the driver.

OPENVPN.EXE     OpenVPN client and server, with Mbed TLS 3.6.8, LZO 2.10, LZ4
DRIVER\         OVPNTAP.OS2, the virtual network adapter, and its .NIF file
DNS-UPDOWN.CMD  Uses the VPN's DNS servers while connected (MANUAL.TXT, 13)
MANUAL.TXT      User's manual: installing, configuring, solving problems
CHECKLST.TXT    What to test, and what you should see
SELFTEST.CMD    Tests that need no driver
*.CFG           Test configurations.  CLIENT.OVPN is a sample for real use.
KEYS\           Public sample keys, for tests only
SRC\            Source of the driver and of the OS/2 changes, build files
LICENSES\       Licence texts

THE DRIVER is not the "OpenVPN Virtual Net Driver" (OPENVPN.SYS) of 2006.  Its
source was never published and its terms do not clearly allow passing it on,
so this one was written to replace it, with the same interface.  OPENVPN.EXE
should work with either.  The old one is in OpenVPN_4-00.zip at
http://hobbesarchive.com (/pub/os2/util/network/vpn).

LICENCE: OpenVPN, LZO and the driver are under the GNU GPL version 2 (LZO and
the driver: or later).  Mbed TLS: Apache 2.0 or GPL 2 or later.  LZ4: BSD.  No
warranty.

COMPLETE SOURCE: SRC\ in this package, plus these unmodified releases:
  OpenVPN 2.7.10   https://github.com/OpenVPN/openvpn      tag v2.7.10
  Mbed TLS 3.6.8   https://github.com/Mbed-TLS/mbedtls     tag v3.6.8
  LZO 2.10         https://www.oberhumer.com/opensource/lzo/
  LZ4 1.10.0       https://github.com/lz4/lz4              tag v1.10.0
Apply the patches in SRC\PATCHES to the first two.
The whole source tree is also at http://brinkbbs.org:8080/robert/ovpn-os2
