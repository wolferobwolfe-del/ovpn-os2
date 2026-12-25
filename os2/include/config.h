/* config.h - hand-written OpenVPN configuration for OS/2 + Open Watcom + mbedTLS */
#define TARGET_OS2 1
#define TARGET_ALIAS "i386-pc-os2-watcom"

#define ENABLE_CRYPTO_MBEDTLS 1
#define HAVE_PSA_CRYPTO_H 1
#define ENABLE_DEBUG 1
#define ENABLE_FRAGMENT 1
#define ENABLE_MANAGEMENT 1
#define ENABLE_NTLM 1
#define ENABLE_OFB_CFB_MODE 1
#define ENABLE_LZO 1
#define HAVE_LZO_LZO1X_H 1
#define ENABLE_LZ4 1
#define ENABLE_PLUGIN 1
#define HAVE_DLFCN_H 1
#define ENABLE_PORT_SHARE 1
/* Not enabled: PKCS11 (no pkcs11-helper or token drivers for OS/2). */

#define HAVE_SA_FAMILY_T 1
#define HAVE_BASENAME 1
#define HAVE_DIRNAME 1
#define HAVE_GETTIMEOFDAY 1
#define HAVE_DAEMON 1
#define HAVE_CHDIR 1
#define HAVE_CHSIZE 1
#define HAVE_DUP 1
#define HAVE_DUP2 1
#define HAVE_GETSOCKNAME 1
#define HAVE_SETSOCKOPT 1
#define HAVE_STRTOK_R 1
#define HAVE_FCNTL_H 1
#define HAVE_IO_H 1

#define IFCONFIG_PATH "ifconfig.exe"
#define ROUTE_PATH    "route.exe"
#define IPROUTE_PATH  ""
#define PLUGIN_LIBDIR "."

#define CONFIGURE_DEFINES "N/A"
#define PACKAGE "openvpn"
#define PACKAGE_NAME "OpenVPN"
#define PACKAGE_VERSION "2.7.10"
#define PACKAGE_STRING "OpenVPN 2.7.10"
#define PACKAGE_BUGREPORT "(unofficial OS/2 port)"
#define DEFAULT_DNS_UPDOWN "dns-updown.cmd" /* only used by "dns-updown force" */
