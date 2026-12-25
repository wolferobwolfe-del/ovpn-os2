@echo off
rem Checks that need no TAP driver.  Run from the kit directory.  Takes about a minute.
if exist *.log del *.log
if exist new?.key del new?.key

echo 1. Program loads
openvpn --version > version.log 2>&1
type version.log

echo 2. Encryption
openvpn --test-crypto --secret keys/ta.key --allow-deprecated-insecure-static-crypto --cipher AES-256-CBC --verb 3 > crypto.log 2>&1
type crypto.log

echo 3. Key generation
openvpn --genkey secret new1.key > genkey.log 2>&1
openvpn --genkey secret new2.key >> genkey.log 2>&1
dir new?.key

echo 4. Default gateway
openvpn --show-gateway --verb 4 > gateway.log 2>&1
type gateway.log

echo 5. TLS tunnel to itself, about 45 seconds
detach openvpn --config tlssrv.cfg
openvpn --config tlscli.cfg
type cli.log

echo Done.  Compare with section 2 of checklst.txt
