# makefile - OpenVPN 2.7.10 + mbedTLS 3.6.8, and the TAP driver, for 32-bit OS/2, Open Watcom wmake
#
#   build.cmd         build openvpn.exe and ovpntap.os2
#   build.cmd clean   delete the objects and the results
#
# build.cmd sets WATCOM and PATH, and collects build\deps.mk.

INC = -i=$(%WATCOM)\h -i=$(%WATCOM)\h\os2
CC  = wcc386
CF  = -zq -x -bt=os2 -bm -za99 -5r -fp5 -fpi87 -sg -ox -w1 -i=os2\include -i=mbedtls\include $(INC)
MF  = -fi=mbedtls_os2_pre.h -i=mbedtls\library -i=mbedtls\3rdparty\everest\include -i=mbedtls\3rdparty\p256-m
OF  = -dHAVE_CONFIG_H -fi=ovpn_os2.h -i=openvpn\include -i=openvpn\src\compat -i=openvpn\src\openvpn -i=lzo\include -i=lz4
LF  = -i=lzo\include -i=lzo\src -i=lz4

M = build\mbedtls
O = build\openvpn

MOBJ = &
  $(M)\aes.obj &
  $(M)\aesce.obj &
  $(M)\aesni.obj &
  $(M)\aria.obj &
  $(M)\asn1parse.obj &
  $(M)\asn1write.obj &
  $(M)\base64.obj &
  $(M)\bignum.obj &
  $(M)\bignum_core.obj &
  $(M)\bignum_mod.obj &
  $(M)\bignum_mod_raw.obj &
  $(M)\block_cipher.obj &
  $(M)\camellia.obj &
  $(M)\ccm.obj &
  $(M)\chacha20.obj &
  $(M)\chachapoly.obj &
  $(M)\cipher.obj &
  $(M)\cipher_wrap.obj &
  $(M)\cmac.obj &
  $(M)\constant_time.obj &
  $(M)\ctr_drbg.obj &
  $(M)\debug.obj &
  $(M)\des.obj &
  $(M)\dhm.obj &
  $(M)\ecdh.obj &
  $(M)\ecdsa.obj &
  $(M)\ecjpake.obj &
  $(M)\ecp.obj &
  $(M)\ecp_curves.obj &
  $(M)\ecp_curves_new.obj &
  $(M)\entropy.obj &
  $(M)\entropy_poll.obj &
  $(M)\error.obj &
  $(M)\gcm.obj &
  $(M)\hkdf.obj &
  $(M)\hmac_drbg.obj &
  $(M)\lmots.obj &
  $(M)\lms.obj &
  $(M)\md.obj &
  $(M)\md5.obj &
  $(M)\memory_buffer_alloc.obj &
  $(M)\mps_reader.obj &
  $(M)\mps_trace.obj &
  $(M)\net_sockets.obj &
  $(M)\nist_kw.obj &
  $(M)\oid.obj &
  $(M)\padlock.obj &
  $(M)\pem.obj &
  $(M)\pk.obj &
  $(M)\pk_ecc.obj &
  $(M)\pk_wrap.obj &
  $(M)\pkcs12.obj &
  $(M)\pkcs5.obj &
  $(M)\pkcs7.obj &
  $(M)\pkparse.obj &
  $(M)\pkwrite.obj &
  $(M)\platform.obj &
  $(M)\platform_util.obj &
  $(M)\poly1305.obj &
  $(M)\psa_crypto.obj &
  $(M)\psa_crypto_aead.obj &
  $(M)\psa_crypto_cipher.obj &
  $(M)\psa_crypto_client.obj &
  $(M)\psa_crypto_driver_wrappers_no_static.obj &
  $(M)\psa_crypto_ecp.obj &
  $(M)\psa_crypto_ffdh.obj &
  $(M)\psa_crypto_hash.obj &
  $(M)\psa_crypto_mac.obj &
  $(M)\psa_crypto_pake.obj &
  $(M)\psa_crypto_random.obj &
  $(M)\psa_crypto_rsa.obj &
  $(M)\psa_crypto_se.obj &
  $(M)\psa_crypto_slot_management.obj &
  $(M)\psa_crypto_storage.obj &
  $(M)\psa_its_file.obj &
  $(M)\psa_util.obj &
  $(M)\ripemd160.obj &
  $(M)\rsa.obj &
  $(M)\rsa_alt_helpers.obj &
  $(M)\sha1.obj &
  $(M)\sha256.obj &
  $(M)\sha3.obj &
  $(M)\sha512.obj &
  $(M)\ssl_cache.obj &
  $(M)\ssl_ciphersuites.obj &
  $(M)\ssl_client.obj &
  $(M)\ssl_cookie.obj &
  $(M)\ssl_debug_helpers_generated.obj &
  $(M)\ssl_msg.obj &
  $(M)\ssl_ticket.obj &
  $(M)\ssl_tls.obj &
  $(M)\ssl_tls12_client.obj &
  $(M)\ssl_tls12_server.obj &
  $(M)\ssl_tls13_client.obj &
  $(M)\ssl_tls13_generic.obj &
  $(M)\ssl_tls13_keys.obj &
  $(M)\ssl_tls13_server.obj &
  $(M)\threading.obj &
  $(M)\timing.obj &
  $(M)\version.obj &
  $(M)\version_features.obj &
  $(M)\x509.obj &
  $(M)\x509_create.obj &
  $(M)\x509_crl.obj &
  $(M)\x509_crt.obj &
  $(M)\x509_csr.obj &
  $(M)\x509write.obj &
  $(M)\x509write_crt.obj &
  $(M)\x509write_csr.obj

OOBJ = &
  $(O)\compat-strsep.obj &
  $(O)\argv.obj &
  $(O)\auth_token.obj &
  $(O)\base64.obj &
  $(O)\buffer.obj &
  $(O)\clinat.obj &
  $(O)\comp-lz4.obj &
  $(O)\comp.obj &
  $(O)\compstub.obj &
  $(O)\console.obj &
  $(O)\console_builtin.obj &
  $(O)\console_systemd.obj &
  $(O)\crypto.obj &
  $(O)\crypto_epoch.obj &
  $(O)\crypto_mbedtls.obj &
  $(O)\crypto_mbedtls_legacy.obj &
  $(O)\dco.obj &
  $(O)\dhcp.obj &
  $(O)\dns.obj &
  $(O)\env_set.obj &
  $(O)\error.obj &
  $(O)\event.obj &
  $(O)\fdmisc.obj &
  $(O)\forward.obj &
  $(O)\fragment.obj &
  $(O)\gremlin.obj &
  $(O)\helper.obj &
  $(O)\httpdigest.obj &
  $(O)\init.obj &
  $(O)\interval.obj &
  $(O)\list.obj &
  $(O)\lladdr.obj &
  $(O)\lzo.obj &
  $(O)\manage.obj &
  $(O)\mbuf.obj &
  $(O)\misc.obj &
  $(O)\mroute.obj &
  $(O)\mss.obj &
  $(O)\mtcp.obj &
  $(O)\mtu.obj &
  $(O)\mudp.obj &
  $(O)\multi.obj &
  $(O)\multi_io.obj &
  $(O)\ntlm.obj &
  $(O)\occ.obj &
  $(O)\openvpn.obj &
  $(O)\options.obj &
  $(O)\options_parse.obj &
  $(O)\options_util.obj &
  $(O)\otime.obj &
  $(O)\packet_id.obj &
  $(O)\ping.obj &
  $(O)\pkcs11.obj &
  $(O)\pkcs11_mbedtls.obj &
  $(O)\platform.obj &
  $(O)\plugin.obj &
  $(O)\pool.obj &
  $(O)\proto.obj &
  $(O)\proxy.obj &
  $(O)\ps.obj &
  $(O)\push.obj &
  $(O)\push_util.obj &
  $(O)\reflect_filter.obj &
  $(O)\reliable.obj &
  $(O)\route.obj &
  $(O)\run_command.obj &
  $(O)\schedule.obj &
  $(O)\session_id.obj &
  $(O)\shaper.obj &
  $(O)\sig.obj &
  $(O)\socket.obj &
  $(O)\socket_util.obj &
  $(O)\socks.obj &
  $(O)\ssl.obj &
  $(O)\ssl_mbedtls.obj &
  $(O)\ssl_ncp.obj &
  $(O)\ssl_pkt.obj &
  $(O)\ssl_util.obj &
  $(O)\ssl_verify.obj &
  $(O)\ssl_verify_mbedtls.obj &
  $(O)\status.obj &
  $(O)\tls_crypt.obj &
  $(O)\tun.obj &
  $(O)\tun_afunix.obj &
  $(O)\vlan.obj &
  $(O)\mbedtls_os2.obj &
  $(O)\ovpn_os2.obj &
  $(O)\tap_os2.obj &
  $(O)\tun_eth.obj &
  $(O)\lz4.obj &
  $(O)\lzo1x_1o.obj &
  $(O)\lzo1x_d2.obj &
  $(O)\lzo_init.obj &
  $(O)\lzo_ptr.obj &
  $(O)\lzo_str.obj &
  $(O)\lzo_util.obj

all: .symbolic openvpn.exe ovpntap.os2

crypto: .symbolic $(MOBJ)
vpn: .symbolic $(OOBJ)

HDRS = os2\include\ovpn_os2.h os2\include\config.h os2\include\mbedtls_os2_pre.h os2\include\mbedtls_os2_config.h

# Which headers each file uses: every compile writes a .d file beside its object (-ad), and
# build.cmd puts them together here.  (wmake's .AUTODEPEND does not see them in OMF objects.)
!include build\deps.mk

# Explicit rules: base64.c, error.c and platform.c exist in both source trees.
$(M)\aes.obj: mbedtls\library\aes.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\aes.c -fo=$@ mbedtls\library\aes.c
$(M)\aesce.obj: mbedtls\library\aesce.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\aesce.c -fo=$@ mbedtls\library\aesce.c
$(M)\aesni.obj: mbedtls\library\aesni.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\aesni.c -fo=$@ mbedtls\library\aesni.c
$(M)\aria.obj: mbedtls\library\aria.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\aria.c -fo=$@ mbedtls\library\aria.c
$(M)\asn1parse.obj: mbedtls\library\asn1parse.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\asn1parse.c -fo=$@ mbedtls\library\asn1parse.c
$(M)\asn1write.obj: mbedtls\library\asn1write.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\asn1write.c -fo=$@ mbedtls\library\asn1write.c
$(M)\base64.obj: mbedtls\library\base64.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\base64.c -fo=$@ mbedtls\library\base64.c
$(M)\bignum.obj: mbedtls\library\bignum.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\bignum.c -fo=$@ mbedtls\library\bignum.c
$(M)\bignum_core.obj: mbedtls\library\bignum_core.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\bignum_core.c -fo=$@ mbedtls\library\bignum_core.c
$(M)\bignum_mod.obj: mbedtls\library\bignum_mod.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\bignum_mod.c -fo=$@ mbedtls\library\bignum_mod.c
$(M)\bignum_mod_raw.obj: mbedtls\library\bignum_mod_raw.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\bignum_mod_raw.c -fo=$@ mbedtls\library\bignum_mod_raw.c
$(M)\block_cipher.obj: mbedtls\library\block_cipher.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\block_cipher.c -fo=$@ mbedtls\library\block_cipher.c
$(M)\camellia.obj: mbedtls\library\camellia.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\camellia.c -fo=$@ mbedtls\library\camellia.c
$(M)\ccm.obj: mbedtls\library\ccm.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ccm.c -fo=$@ mbedtls\library\ccm.c
$(M)\chacha20.obj: mbedtls\library\chacha20.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\chacha20.c -fo=$@ mbedtls\library\chacha20.c
$(M)\chachapoly.obj: mbedtls\library\chachapoly.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\chachapoly.c -fo=$@ mbedtls\library\chachapoly.c
$(M)\cipher.obj: mbedtls\library\cipher.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\cipher.c -fo=$@ mbedtls\library\cipher.c
$(M)\cipher_wrap.obj: mbedtls\library\cipher_wrap.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\cipher_wrap.c -fo=$@ mbedtls\library\cipher_wrap.c
$(M)\cmac.obj: mbedtls\library\cmac.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\cmac.c -fo=$@ mbedtls\library\cmac.c
$(M)\constant_time.obj: mbedtls\library\constant_time.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\constant_time.c -fo=$@ mbedtls\library\constant_time.c
$(M)\ctr_drbg.obj: mbedtls\library\ctr_drbg.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ctr_drbg.c -fo=$@ mbedtls\library\ctr_drbg.c
$(M)\debug.obj: mbedtls\library\debug.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\debug.c -fo=$@ mbedtls\library\debug.c
$(M)\des.obj: mbedtls\library\des.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\des.c -fo=$@ mbedtls\library\des.c
$(M)\dhm.obj: mbedtls\library\dhm.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\dhm.c -fo=$@ mbedtls\library\dhm.c
$(M)\ecdh.obj: mbedtls\library\ecdh.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ecdh.c -fo=$@ mbedtls\library\ecdh.c
$(M)\ecdsa.obj: mbedtls\library\ecdsa.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ecdsa.c -fo=$@ mbedtls\library\ecdsa.c
$(M)\ecjpake.obj: mbedtls\library\ecjpake.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ecjpake.c -fo=$@ mbedtls\library\ecjpake.c
$(M)\ecp.obj: mbedtls\library\ecp.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ecp.c -fo=$@ mbedtls\library\ecp.c
$(M)\ecp_curves.obj: mbedtls\library\ecp_curves.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ecp_curves.c -fo=$@ mbedtls\library\ecp_curves.c
$(M)\ecp_curves_new.obj: mbedtls\library\ecp_curves_new.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ecp_curves_new.c -fo=$@ mbedtls\library\ecp_curves_new.c
$(M)\entropy.obj: mbedtls\library\entropy.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\entropy.c -fo=$@ mbedtls\library\entropy.c
$(M)\entropy_poll.obj: mbedtls\library\entropy_poll.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\entropy_poll.c -fo=$@ mbedtls\library\entropy_poll.c
$(M)\error.obj: mbedtls\library\error.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\error.c -fo=$@ mbedtls\library\error.c
$(M)\gcm.obj: mbedtls\library\gcm.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\gcm.c -fo=$@ mbedtls\library\gcm.c
$(M)\hkdf.obj: mbedtls\library\hkdf.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\hkdf.c -fo=$@ mbedtls\library\hkdf.c
$(M)\hmac_drbg.obj: mbedtls\library\hmac_drbg.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\hmac_drbg.c -fo=$@ mbedtls\library\hmac_drbg.c
$(M)\lmots.obj: mbedtls\library\lmots.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\lmots.c -fo=$@ mbedtls\library\lmots.c
$(M)\lms.obj: mbedtls\library\lms.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\lms.c -fo=$@ mbedtls\library\lms.c
$(M)\md.obj: mbedtls\library\md.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\md.c -fo=$@ mbedtls\library\md.c
$(M)\md5.obj: mbedtls\library\md5.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\md5.c -fo=$@ mbedtls\library\md5.c
$(M)\memory_buffer_alloc.obj: mbedtls\library\memory_buffer_alloc.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\memory_buffer_alloc.c -fo=$@ mbedtls\library\memory_buffer_alloc.c
$(M)\mps_reader.obj: mbedtls\library\mps_reader.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\mps_reader.c -fo=$@ mbedtls\library\mps_reader.c
$(M)\mps_trace.obj: mbedtls\library\mps_trace.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\mps_trace.c -fo=$@ mbedtls\library\mps_trace.c
$(M)\net_sockets.obj: mbedtls\library\net_sockets.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\net_sockets.c -fo=$@ mbedtls\library\net_sockets.c
$(M)\nist_kw.obj: mbedtls\library\nist_kw.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\nist_kw.c -fo=$@ mbedtls\library\nist_kw.c
$(M)\oid.obj: mbedtls\library\oid.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\oid.c -fo=$@ mbedtls\library\oid.c
$(M)\padlock.obj: mbedtls\library\padlock.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\padlock.c -fo=$@ mbedtls\library\padlock.c
$(M)\pem.obj: mbedtls\library\pem.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pem.c -fo=$@ mbedtls\library\pem.c
$(M)\pk.obj: mbedtls\library\pk.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pk.c -fo=$@ mbedtls\library\pk.c
$(M)\pk_ecc.obj: mbedtls\library\pk_ecc.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pk_ecc.c -fo=$@ mbedtls\library\pk_ecc.c
$(M)\pk_wrap.obj: mbedtls\library\pk_wrap.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pk_wrap.c -fo=$@ mbedtls\library\pk_wrap.c
$(M)\pkcs12.obj: mbedtls\library\pkcs12.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pkcs12.c -fo=$@ mbedtls\library\pkcs12.c
$(M)\pkcs5.obj: mbedtls\library\pkcs5.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pkcs5.c -fo=$@ mbedtls\library\pkcs5.c
$(M)\pkcs7.obj: mbedtls\library\pkcs7.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pkcs7.c -fo=$@ mbedtls\library\pkcs7.c
$(M)\pkparse.obj: mbedtls\library\pkparse.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pkparse.c -fo=$@ mbedtls\library\pkparse.c
$(M)\pkwrite.obj: mbedtls\library\pkwrite.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\pkwrite.c -fo=$@ mbedtls\library\pkwrite.c
$(M)\platform.obj: mbedtls\library\platform.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\platform.c -fo=$@ mbedtls\library\platform.c
$(M)\platform_util.obj: mbedtls\library\platform_util.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\platform_util.c -fo=$@ mbedtls\library\platform_util.c
$(M)\poly1305.obj: mbedtls\library\poly1305.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\poly1305.c -fo=$@ mbedtls\library\poly1305.c
$(M)\psa_crypto.obj: mbedtls\library\psa_crypto.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto.c -fo=$@ mbedtls\library\psa_crypto.c
$(M)\psa_crypto_aead.obj: mbedtls\library\psa_crypto_aead.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_aead.c -fo=$@ mbedtls\library\psa_crypto_aead.c
$(M)\psa_crypto_cipher.obj: mbedtls\library\psa_crypto_cipher.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_cipher.c -fo=$@ mbedtls\library\psa_crypto_cipher.c
$(M)\psa_crypto_client.obj: mbedtls\library\psa_crypto_client.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_client.c -fo=$@ mbedtls\library\psa_crypto_client.c
$(M)\psa_crypto_driver_wrappers_no_static.obj: mbedtls\library\psa_crypto_driver_wrappers_no_static.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_driver_wrappers_no_static.c -fo=$@ mbedtls\library\psa_crypto_driver_wrappers_no_static.c
$(M)\psa_crypto_ecp.obj: mbedtls\library\psa_crypto_ecp.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_ecp.c -fo=$@ mbedtls\library\psa_crypto_ecp.c
$(M)\psa_crypto_ffdh.obj: mbedtls\library\psa_crypto_ffdh.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_ffdh.c -fo=$@ mbedtls\library\psa_crypto_ffdh.c
$(M)\psa_crypto_hash.obj: mbedtls\library\psa_crypto_hash.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_hash.c -fo=$@ mbedtls\library\psa_crypto_hash.c
$(M)\psa_crypto_mac.obj: mbedtls\library\psa_crypto_mac.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_mac.c -fo=$@ mbedtls\library\psa_crypto_mac.c
$(M)\psa_crypto_pake.obj: mbedtls\library\psa_crypto_pake.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_pake.c -fo=$@ mbedtls\library\psa_crypto_pake.c
$(M)\psa_crypto_random.obj: mbedtls\library\psa_crypto_random.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_random.c -fo=$@ mbedtls\library\psa_crypto_random.c
$(M)\psa_crypto_rsa.obj: mbedtls\library\psa_crypto_rsa.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_rsa.c -fo=$@ mbedtls\library\psa_crypto_rsa.c
$(M)\psa_crypto_se.obj: mbedtls\library\psa_crypto_se.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_se.c -fo=$@ mbedtls\library\psa_crypto_se.c
$(M)\psa_crypto_slot_management.obj: mbedtls\library\psa_crypto_slot_management.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_slot_management.c -fo=$@ mbedtls\library\psa_crypto_slot_management.c
$(M)\psa_crypto_storage.obj: mbedtls\library\psa_crypto_storage.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_crypto_storage.c -fo=$@ mbedtls\library\psa_crypto_storage.c
$(M)\psa_its_file.obj: mbedtls\library\psa_its_file.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_its_file.c -fo=$@ mbedtls\library\psa_its_file.c
$(M)\psa_util.obj: mbedtls\library\psa_util.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\psa_util.c -fo=$@ mbedtls\library\psa_util.c
$(M)\ripemd160.obj: mbedtls\library\ripemd160.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ripemd160.c -fo=$@ mbedtls\library\ripemd160.c
$(M)\rsa.obj: mbedtls\library\rsa.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\rsa.c -fo=$@ mbedtls\library\rsa.c
$(M)\rsa_alt_helpers.obj: mbedtls\library\rsa_alt_helpers.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\rsa_alt_helpers.c -fo=$@ mbedtls\library\rsa_alt_helpers.c
$(M)\sha1.obj: mbedtls\library\sha1.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\sha1.c -fo=$@ mbedtls\library\sha1.c
$(M)\sha256.obj: mbedtls\library\sha256.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\sha256.c -fo=$@ mbedtls\library\sha256.c
$(M)\sha3.obj: mbedtls\library\sha3.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\sha3.c -fo=$@ mbedtls\library\sha3.c
$(M)\sha512.obj: mbedtls\library\sha512.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\sha512.c -fo=$@ mbedtls\library\sha512.c
$(M)\ssl_cache.obj: mbedtls\library\ssl_cache.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_cache.c -fo=$@ mbedtls\library\ssl_cache.c
$(M)\ssl_ciphersuites.obj: mbedtls\library\ssl_ciphersuites.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_ciphersuites.c -fo=$@ mbedtls\library\ssl_ciphersuites.c
$(M)\ssl_client.obj: mbedtls\library\ssl_client.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_client.c -fo=$@ mbedtls\library\ssl_client.c
$(M)\ssl_cookie.obj: mbedtls\library\ssl_cookie.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_cookie.c -fo=$@ mbedtls\library\ssl_cookie.c
$(M)\ssl_debug_helpers_generated.obj: mbedtls\library\ssl_debug_helpers_generated.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_debug_helpers_generated.c -fo=$@ mbedtls\library\ssl_debug_helpers_generated.c
$(M)\ssl_msg.obj: mbedtls\library\ssl_msg.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_msg.c -fo=$@ mbedtls\library\ssl_msg.c
$(M)\ssl_ticket.obj: mbedtls\library\ssl_ticket.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_ticket.c -fo=$@ mbedtls\library\ssl_ticket.c
$(M)\ssl_tls.obj: mbedtls\library\ssl_tls.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls.c -fo=$@ mbedtls\library\ssl_tls.c
$(M)\ssl_tls12_client.obj: mbedtls\library\ssl_tls12_client.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls12_client.c -fo=$@ mbedtls\library\ssl_tls12_client.c
$(M)\ssl_tls12_server.obj: mbedtls\library\ssl_tls12_server.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls12_server.c -fo=$@ mbedtls\library\ssl_tls12_server.c
$(M)\ssl_tls13_client.obj: mbedtls\library\ssl_tls13_client.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls13_client.c -fo=$@ mbedtls\library\ssl_tls13_client.c
$(M)\ssl_tls13_generic.obj: mbedtls\library\ssl_tls13_generic.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls13_generic.c -fo=$@ mbedtls\library\ssl_tls13_generic.c
$(M)\ssl_tls13_keys.obj: mbedtls\library\ssl_tls13_keys.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls13_keys.c -fo=$@ mbedtls\library\ssl_tls13_keys.c
$(M)\ssl_tls13_server.obj: mbedtls\library\ssl_tls13_server.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\ssl_tls13_server.c -fo=$@ mbedtls\library\ssl_tls13_server.c
$(M)\threading.obj: mbedtls\library\threading.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\threading.c -fo=$@ mbedtls\library\threading.c
$(M)\timing.obj: mbedtls\library\timing.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\timing.c -fo=$@ mbedtls\library\timing.c
$(M)\version.obj: mbedtls\library\version.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\version.c -fo=$@ mbedtls\library\version.c
$(M)\version_features.obj: mbedtls\library\version_features.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\version_features.c -fo=$@ mbedtls\library\version_features.c
$(M)\x509.obj: mbedtls\library\x509.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509.c -fo=$@ mbedtls\library\x509.c
$(M)\x509_create.obj: mbedtls\library\x509_create.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509_create.c -fo=$@ mbedtls\library\x509_create.c
$(M)\x509_crl.obj: mbedtls\library\x509_crl.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509_crl.c -fo=$@ mbedtls\library\x509_crl.c
$(M)\x509_crt.obj: mbedtls\library\x509_crt.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509_crt.c -fo=$@ mbedtls\library\x509_crt.c
$(M)\x509_csr.obj: mbedtls\library\x509_csr.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509_csr.c -fo=$@ mbedtls\library\x509_csr.c
$(M)\x509write.obj: mbedtls\library\x509write.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509write.c -fo=$@ mbedtls\library\x509write.c
$(M)\x509write_crt.obj: mbedtls\library\x509write_crt.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509write_crt.c -fo=$@ mbedtls\library\x509write_crt.c
$(M)\x509write_csr.obj: mbedtls\library\x509write_csr.c $(HDRS)
  $(CC) $(CF) $(MF) -ad=$^*.d -adt=$@ -add=mbedtls\library\x509write_csr.c -fo=$@ mbedtls\library\x509write_csr.c
$(O)\compat-strsep.obj: openvpn\src\compat\compat-strsep.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\compat\compat-strsep.c -fo=$@ openvpn\src\compat\compat-strsep.c
$(O)\argv.obj: openvpn\src\openvpn\argv.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\argv.c -fo=$@ openvpn\src\openvpn\argv.c
$(O)\auth_token.obj: openvpn\src\openvpn\auth_token.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\auth_token.c -fo=$@ openvpn\src\openvpn\auth_token.c
$(O)\base64.obj: openvpn\src\openvpn\base64.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\base64.c -fo=$@ openvpn\src\openvpn\base64.c
$(O)\buffer.obj: openvpn\src\openvpn\buffer.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\buffer.c -fo=$@ openvpn\src\openvpn\buffer.c
$(O)\clinat.obj: openvpn\src\openvpn\clinat.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\clinat.c -fo=$@ openvpn\src\openvpn\clinat.c
$(O)\comp-lz4.obj: openvpn\src\openvpn\comp-lz4.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\comp-lz4.c -fo=$@ openvpn\src\openvpn\comp-lz4.c
$(O)\comp.obj: openvpn\src\openvpn\comp.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\comp.c -fo=$@ openvpn\src\openvpn\comp.c
$(O)\compstub.obj: openvpn\src\openvpn\compstub.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\compstub.c -fo=$@ openvpn\src\openvpn\compstub.c
$(O)\console.obj: openvpn\src\openvpn\console.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\console.c -fo=$@ openvpn\src\openvpn\console.c
$(O)\console_builtin.obj: openvpn\src\openvpn\console_builtin.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\console_builtin.c -fo=$@ openvpn\src\openvpn\console_builtin.c
$(O)\console_systemd.obj: openvpn\src\openvpn\console_systemd.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\console_systemd.c -fo=$@ openvpn\src\openvpn\console_systemd.c
$(O)\crypto.obj: openvpn\src\openvpn\crypto.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\crypto.c -fo=$@ openvpn\src\openvpn\crypto.c
$(O)\crypto_epoch.obj: openvpn\src\openvpn\crypto_epoch.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\crypto_epoch.c -fo=$@ openvpn\src\openvpn\crypto_epoch.c
$(O)\crypto_mbedtls.obj: openvpn\src\openvpn\crypto_mbedtls.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\crypto_mbedtls.c -fo=$@ openvpn\src\openvpn\crypto_mbedtls.c
$(O)\crypto_mbedtls_legacy.obj: openvpn\src\openvpn\crypto_mbedtls_legacy.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\crypto_mbedtls_legacy.c -fo=$@ openvpn\src\openvpn\crypto_mbedtls_legacy.c
$(O)\dco.obj: openvpn\src\openvpn\dco.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\dco.c -fo=$@ openvpn\src\openvpn\dco.c
$(O)\dhcp.obj: openvpn\src\openvpn\dhcp.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\dhcp.c -fo=$@ openvpn\src\openvpn\dhcp.c
$(O)\dns.obj: openvpn\src\openvpn\dns.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\dns.c -fo=$@ openvpn\src\openvpn\dns.c
$(O)\env_set.obj: openvpn\src\openvpn\env_set.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\env_set.c -fo=$@ openvpn\src\openvpn\env_set.c
$(O)\error.obj: openvpn\src\openvpn\error.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\error.c -fo=$@ openvpn\src\openvpn\error.c
$(O)\event.obj: openvpn\src\openvpn\event.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\event.c -fo=$@ openvpn\src\openvpn\event.c
$(O)\fdmisc.obj: openvpn\src\openvpn\fdmisc.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\fdmisc.c -fo=$@ openvpn\src\openvpn\fdmisc.c
$(O)\forward.obj: openvpn\src\openvpn\forward.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\forward.c -fo=$@ openvpn\src\openvpn\forward.c
$(O)\fragment.obj: openvpn\src\openvpn\fragment.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\fragment.c -fo=$@ openvpn\src\openvpn\fragment.c
$(O)\gremlin.obj: openvpn\src\openvpn\gremlin.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\gremlin.c -fo=$@ openvpn\src\openvpn\gremlin.c
$(O)\helper.obj: openvpn\src\openvpn\helper.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\helper.c -fo=$@ openvpn\src\openvpn\helper.c
$(O)\httpdigest.obj: openvpn\src\openvpn\httpdigest.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\httpdigest.c -fo=$@ openvpn\src\openvpn\httpdigest.c
$(O)\init.obj: openvpn\src\openvpn\init.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\init.c -fo=$@ openvpn\src\openvpn\init.c
$(O)\interval.obj: openvpn\src\openvpn\interval.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\interval.c -fo=$@ openvpn\src\openvpn\interval.c
$(O)\list.obj: openvpn\src\openvpn\list.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\list.c -fo=$@ openvpn\src\openvpn\list.c
$(O)\lladdr.obj: openvpn\src\openvpn\lladdr.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\lladdr.c -fo=$@ openvpn\src\openvpn\lladdr.c
$(O)\lzo.obj: openvpn\src\openvpn\lzo.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\lzo.c -fo=$@ openvpn\src\openvpn\lzo.c
$(O)\manage.obj: openvpn\src\openvpn\manage.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\manage.c -fo=$@ openvpn\src\openvpn\manage.c
$(O)\mbuf.obj: openvpn\src\openvpn\mbuf.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\mbuf.c -fo=$@ openvpn\src\openvpn\mbuf.c
$(O)\misc.obj: openvpn\src\openvpn\misc.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\misc.c -fo=$@ openvpn\src\openvpn\misc.c
$(O)\mroute.obj: openvpn\src\openvpn\mroute.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\mroute.c -fo=$@ openvpn\src\openvpn\mroute.c
$(O)\mss.obj: openvpn\src\openvpn\mss.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\mss.c -fo=$@ openvpn\src\openvpn\mss.c
$(O)\mtcp.obj: openvpn\src\openvpn\mtcp.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\mtcp.c -fo=$@ openvpn\src\openvpn\mtcp.c
$(O)\mtu.obj: openvpn\src\openvpn\mtu.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\mtu.c -fo=$@ openvpn\src\openvpn\mtu.c
$(O)\mudp.obj: openvpn\src\openvpn\mudp.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\mudp.c -fo=$@ openvpn\src\openvpn\mudp.c
$(O)\multi.obj: openvpn\src\openvpn\multi.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\multi.c -fo=$@ openvpn\src\openvpn\multi.c
$(O)\multi_io.obj: openvpn\src\openvpn\multi_io.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\multi_io.c -fo=$@ openvpn\src\openvpn\multi_io.c
$(O)\ntlm.obj: openvpn\src\openvpn\ntlm.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ntlm.c -fo=$@ openvpn\src\openvpn\ntlm.c
$(O)\occ.obj: openvpn\src\openvpn\occ.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\occ.c -fo=$@ openvpn\src\openvpn\occ.c
$(O)\openvpn.obj: openvpn\src\openvpn\openvpn.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\openvpn.c -fo=$@ openvpn\src\openvpn\openvpn.c
$(O)\options.obj: openvpn\src\openvpn\options.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\options.c -fo=$@ openvpn\src\openvpn\options.c
$(O)\options_parse.obj: openvpn\src\openvpn\options_parse.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\options_parse.c -fo=$@ openvpn\src\openvpn\options_parse.c
$(O)\options_util.obj: openvpn\src\openvpn\options_util.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\options_util.c -fo=$@ openvpn\src\openvpn\options_util.c
$(O)\otime.obj: openvpn\src\openvpn\otime.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\otime.c -fo=$@ openvpn\src\openvpn\otime.c
$(O)\packet_id.obj: openvpn\src\openvpn\packet_id.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\packet_id.c -fo=$@ openvpn\src\openvpn\packet_id.c
$(O)\ping.obj: openvpn\src\openvpn\ping.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ping.c -fo=$@ openvpn\src\openvpn\ping.c
$(O)\pkcs11.obj: openvpn\src\openvpn\pkcs11.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\pkcs11.c -fo=$@ openvpn\src\openvpn\pkcs11.c
$(O)\pkcs11_mbedtls.obj: openvpn\src\openvpn\pkcs11_mbedtls.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\pkcs11_mbedtls.c -fo=$@ openvpn\src\openvpn\pkcs11_mbedtls.c
$(O)\platform.obj: openvpn\src\openvpn\platform.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\platform.c -fo=$@ openvpn\src\openvpn\platform.c
$(O)\plugin.obj: openvpn\src\openvpn\plugin.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\plugin.c -fo=$@ openvpn\src\openvpn\plugin.c
$(O)\pool.obj: openvpn\src\openvpn\pool.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\pool.c -fo=$@ openvpn\src\openvpn\pool.c
$(O)\proto.obj: openvpn\src\openvpn\proto.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\proto.c -fo=$@ openvpn\src\openvpn\proto.c
$(O)\proxy.obj: openvpn\src\openvpn\proxy.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\proxy.c -fo=$@ openvpn\src\openvpn\proxy.c
$(O)\ps.obj: openvpn\src\openvpn\ps.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ps.c -fo=$@ openvpn\src\openvpn\ps.c
$(O)\push.obj: openvpn\src\openvpn\push.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\push.c -fo=$@ openvpn\src\openvpn\push.c
$(O)\push_util.obj: openvpn\src\openvpn\push_util.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\push_util.c -fo=$@ openvpn\src\openvpn\push_util.c
$(O)\reflect_filter.obj: openvpn\src\openvpn\reflect_filter.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\reflect_filter.c -fo=$@ openvpn\src\openvpn\reflect_filter.c
$(O)\reliable.obj: openvpn\src\openvpn\reliable.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\reliable.c -fo=$@ openvpn\src\openvpn\reliable.c
$(O)\route.obj: openvpn\src\openvpn\route.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\route.c -fo=$@ openvpn\src\openvpn\route.c
$(O)\run_command.obj: openvpn\src\openvpn\run_command.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\run_command.c -fo=$@ openvpn\src\openvpn\run_command.c
$(O)\schedule.obj: openvpn\src\openvpn\schedule.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\schedule.c -fo=$@ openvpn\src\openvpn\schedule.c
$(O)\session_id.obj: openvpn\src\openvpn\session_id.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\session_id.c -fo=$@ openvpn\src\openvpn\session_id.c
$(O)\shaper.obj: openvpn\src\openvpn\shaper.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\shaper.c -fo=$@ openvpn\src\openvpn\shaper.c
$(O)\sig.obj: openvpn\src\openvpn\sig.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\sig.c -fo=$@ openvpn\src\openvpn\sig.c
$(O)\socket.obj: openvpn\src\openvpn\socket.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\socket.c -fo=$@ openvpn\src\openvpn\socket.c
$(O)\socket_util.obj: openvpn\src\openvpn\socket_util.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\socket_util.c -fo=$@ openvpn\src\openvpn\socket_util.c
$(O)\socks.obj: openvpn\src\openvpn\socks.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\socks.c -fo=$@ openvpn\src\openvpn\socks.c
$(O)\ssl.obj: openvpn\src\openvpn\ssl.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl.c -fo=$@ openvpn\src\openvpn\ssl.c
$(O)\ssl_mbedtls.obj: openvpn\src\openvpn\ssl_mbedtls.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl_mbedtls.c -fo=$@ openvpn\src\openvpn\ssl_mbedtls.c
$(O)\ssl_ncp.obj: openvpn\src\openvpn\ssl_ncp.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl_ncp.c -fo=$@ openvpn\src\openvpn\ssl_ncp.c
$(O)\ssl_pkt.obj: openvpn\src\openvpn\ssl_pkt.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl_pkt.c -fo=$@ openvpn\src\openvpn\ssl_pkt.c
$(O)\ssl_util.obj: openvpn\src\openvpn\ssl_util.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl_util.c -fo=$@ openvpn\src\openvpn\ssl_util.c
$(O)\ssl_verify.obj: openvpn\src\openvpn\ssl_verify.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl_verify.c -fo=$@ openvpn\src\openvpn\ssl_verify.c
$(O)\ssl_verify_mbedtls.obj: openvpn\src\openvpn\ssl_verify_mbedtls.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\ssl_verify_mbedtls.c -fo=$@ openvpn\src\openvpn\ssl_verify_mbedtls.c
$(O)\status.obj: openvpn\src\openvpn\status.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\status.c -fo=$@ openvpn\src\openvpn\status.c
$(O)\tls_crypt.obj: openvpn\src\openvpn\tls_crypt.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\tls_crypt.c -fo=$@ openvpn\src\openvpn\tls_crypt.c
$(O)\tun.obj: openvpn\src\openvpn\tun.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\tun.c -fo=$@ openvpn\src\openvpn\tun.c
$(O)\tun_afunix.obj: openvpn\src\openvpn\tun_afunix.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\tun_afunix.c -fo=$@ openvpn\src\openvpn\tun_afunix.c
$(O)\vlan.obj: openvpn\src\openvpn\vlan.c $(HDRS)
  $(CC) $(CF) $(OF) -ad=$^*.d -adt=$@ -add=openvpn\src\openvpn\vlan.c -fo=$@ openvpn\src\openvpn\vlan.c
$(O)\mbedtls_os2.obj: os2\mbedtls_os2.c $(HDRS)
  $(CC) $(CF) -dOVPN_OS2_IMPL $(OF) -ad=$^*.d -adt=$@ -add=os2\mbedtls_os2.c -fo=$@ os2\mbedtls_os2.c
$(O)\ovpn_os2.obj: os2\ovpn_os2.c $(HDRS)
  $(CC) $(CF) -dOVPN_OS2_IMPL $(OF) -ad=$^*.d -adt=$@ -add=os2\ovpn_os2.c -fo=$@ os2\ovpn_os2.c
$(O)\tap_os2.obj: os2\tap_os2.c $(HDRS)
  $(CC) $(CF) -dOVPN_OS2_IMPL $(OF) -ad=$^*.d -adt=$@ -add=os2\tap_os2.c -fo=$@ os2\tap_os2.c
$(O)\tun_eth.obj: os2\tun_eth.c os2\tun_eth.h
  $(CC) $(CF) -ad=$^*.d -adt=$@ -add=os2\tun_eth.c -fo=$@ os2\tun_eth.c
$(O)\lz4.obj: lz4\lz4.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lz4\lz4.c -fo=$@ lz4\lz4.c
$(O)\lzo1x_1o.obj: lzo\src\lzo1x_1o.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lzo\src\lzo1x_1o.c -fo=$@ lzo\src\lzo1x_1o.c
$(O)\lzo1x_d2.obj: lzo\src\lzo1x_d2.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lzo\src\lzo1x_d2.c -fo=$@ lzo\src\lzo1x_d2.c
$(O)\lzo_init.obj: lzo\src\lzo_init.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lzo\src\lzo_init.c -fo=$@ lzo\src\lzo_init.c
$(O)\lzo_ptr.obj: lzo\src\lzo_ptr.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lzo\src\lzo_ptr.c -fo=$@ lzo\src\lzo_ptr.c
$(O)\lzo_str.obj: lzo\src\lzo_str.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lzo\src\lzo_str.c -fo=$@ lzo\src\lzo_str.c
$(O)\lzo_util.obj: lzo\src\lzo_util.c
  $(CC) $(CF) $(LF) -ad=$^*.d -adt=$@ -add=lzo\src\lzo_util.c -fo=$@ lzo\src\lzo_util.c

DRV = driver\devhdr.asm driver\ovpntap.c driver\config.c driver\ovpntap.h driver\ndis2.h driver\makefile
ovpntap.os2: $(DRV)
  cd driver
  wmake -h all
  cd ..

openvpn.exe: $(MOBJ) $(OOBJ) makefile
  %create build\openvpn.lnk
  @%append build\openvpn.lnk system os2v2
  @%append build\openvpn.lnk name openvpn.exe
  @%append build\openvpn.lnk option quiet, map=build\openvpn.map, stack=1m, eliminate, caseexact
  @%append build\openvpn.lnk option description 'OpenVPN 2.7.10 (mbedTLS 3.6.8) for OS/2'
  @for %i in ($(MOBJ) $(OOBJ)) do @%append build\openvpn.lnk file %i
  @%append build\openvpn.lnk library tcpip32
  wlink @build\openvpn.lnk

clean: .symbolic
  @if exist build\mbedtls\*.obj del build\mbedtls\*.obj
  @if exist build\mbedtls\*.d del build\mbedtls\*.d
  @if exist build\openvpn\*.obj del build\openvpn\*.obj
  @if exist build\openvpn\*.d del build\openvpn\*.d
  @if exist openvpn.exe del openvpn.exe
  @if exist build\driver\*.obj del build\driver\*.obj
  @if exist ovpntap.os2 del ovpntap.os2
