/* Force-included into mbedTLS sources: same signed time_t as OpenVPN, and the
 * user configuration (wcc386 cannot take a quoted -d value reliably). */
#ifndef _TIME_T_DEFINED
#define _TIME_T_DEFINED
#define _TIME_T_DEFINED_
typedef long time_t;
typedef time_t __w_time_t;
#endif
#define MBEDTLS_USER_CONFIG_FILE "mbedtls_os2_config.h"
