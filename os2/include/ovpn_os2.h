/*
 * ovpn_os2.h - OS/2 (Open Watcom) compatibility layer for OpenVPN 2.7
 *
 * Force-included (wcc386 -fi=) ahead of every OpenVPN source file.  It pulls
 * in the Watcom and OS/2 TCP/IP headers in an order that works, then supplies
 * the POSIX / RFC 3493 pieces the 32-bit OS/2 stack does not have.
 */
#ifndef OVPN_OS2_H
#define OVPN_OS2_H


#ifndef __OS2__
#error "ovpn_os2.h is for OS/2 targets only (wcc386 -bt=os2)"
#endif

/* Watcom's time_t is unsigned.  OpenVPN subtracts time_t values and tests the
 * result for < 0, so it needs a signed one.  Same size, so the ABI is unchanged. */
#ifndef _TIME_T_DEFINED
#define _TIME_T_DEFINED
#define _TIME_T_DEFINED_
typedef long time_t;
typedef time_t __w_time_t;
#endif

/* Entries per fd_set.  OS/2 fd_sets are arrays, not bitmaps. */
#define MBEDTLS_USER_CONFIG_FILE "mbedtls_os2_config.h"

#ifndef FD_SETSIZE
#define FD_SETSIZE 512
#endif

#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdarg.h>
#include <limits.h>
#include <errno.h>
#include <assert.h>
#include <time.h>
#include <signal.h>
#include <fcntl.h>
#include <io.h>
#include <types.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/uio.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <net/if.h>
#include <tcpustd.h>
#include <unistd.h>
#include <libgen.h>

#ifndef __attribute__
#define __attribute__(x)
#endif
#ifndef static_assert
#define static_assert(e, m) extern int ovpn_static_assert_[(e) ? 1 : -1]
#endif

/* ---- errno values the C library lacks (numbered as in nerrno.h) ---- */
#define EWOULDBLOCK     EAGAIN
#define EINPROGRESS     10036
#define EALREADY        10037
#define ENOTSOCK        10038
#define EDESTADDRREQ    10039
#define EMSGSIZE        10040
#define EPROTOTYPE      10041
#define ENOPROTOOPT     10042
#define EPROTONOSUPPORT 10043
#define EOPNOTSUPP      10045
#define ENOTSUP         EOPNOTSUPP
#define EAFNOSUPPORT    10047
#define EADDRINUSE      10048
#define EADDRNOTAVAIL   10049
#define ENETDOWN        10050
#define ENETUNREACH     10051
#define ENETRESET       10052
#define ECONNABORTED    10053
#define ECONNRESET      10054
#define ENOBUFS         10055
#define EISCONN         10056
#define ENOTCONN        10057
#define ETIMEDOUT       10060
#define ECONNREFUSED    10061
#define EHOSTDOWN       10064
#define EHOSTUNREACH    10065

/* ---- basic types ---- */
typedef int           socklen_t;
typedef unsigned char sa_family_t;
typedef long          suseconds_t;
typedef uint32_t      in_addr_t;
typedef unsigned short in_port_t;

/* ---- IPv6: types only.  The OS/2 stack is IPv4-only; these exist so that
 *      OpenVPN can parse and carry IPv6 addresses. ---- */
struct in6_addr
{
    union
    {
        uint8_t  u8[16];
        uint16_t u16[8];
        uint32_t u32[4];
    } in6_u;
};
#define s6_addr   in6_u.u8
#define s6_addr32 in6_u.u32

struct sockaddr_in6
{
    u_char          sin6_len;
    u_char          sin6_family;
    u_short         sin6_port;
    uint32_t        sin6_flowinfo;
    struct in6_addr sin6_addr;
    uint32_t        sin6_scope_id;
};

struct sockaddr_storage
{
    u_char   ss_len;
    u_char   ss_family;
    char     ss_pad[2];
    uint32_t ss_data[31];
};

extern const struct in6_addr in6addr_any;
#define IN6ADDR_ANY_INIT { { { 0 } } }
#define INADDR_LOOPBACK  ((u_long)0x7f000001)

#define INET_ADDRSTRLEN  16
#define INET6_ADDRSTRLEN 46
#define IPPROTO_IPV6     41
#define IPPROTO_ICMPV6   58
#define IPV6_V6ONLY      27

#define IN6_IS_ADDR_UNSPECIFIED(a) \
    ((a)->s6_addr32[0] == 0 && (a)->s6_addr32[1] == 0 && (a)->s6_addr32[2] == 0 && (a)->s6_addr32[3] == 0)
#define IN6_IS_ADDR_LOOPBACK(a) \
    ((a)->s6_addr32[0] == 0 && (a)->s6_addr32[1] == 0 && (a)->s6_addr32[2] == 0 \
     && (a)->s6_addr[12] == 0 && (a)->s6_addr[13] == 0 && (a)->s6_addr[14] == 0 && (a)->s6_addr[15] == 1)
#define IN6_IS_ADDR_LINKLOCAL(a) ((a)->s6_addr[0] == 0xfe && ((a)->s6_addr[1] & 0xc0) == 0x80)
#define IN6_IS_ADDR_MULTICAST(a) ((a)->s6_addr[0] == 0xff)
#define IN6_IS_ADDR_V4MAPPED(a) \
    ((a)->s6_addr32[0] == 0 && (a)->s6_addr32[1] == 0 && (a)->s6_addr[8] == 0 \
     && (a)->s6_addr[9] == 0 && (a)->s6_addr[10] == 0xff && (a)->s6_addr[11] == 0xff)
#define IN6_ARE_ADDR_EQUAL(a, b) (memcmp((a), (b), sizeof(struct in6_addr)) == 0)

/* ---- name resolution ---- */
struct addrinfo
{
    int              ai_flags;
    int              ai_family;
    int              ai_socktype;
    int              ai_protocol;
    socklen_t        ai_addrlen;
    char            *ai_canonname;
    struct sockaddr *ai_addr;
    struct addrinfo *ai_next;
};

#define AI_PASSIVE     0x01
#define AI_CANONNAME   0x02
#define AI_NUMERICHOST 0x04

#define EAI_AGAIN    2
#define EAI_BADFLAGS 3
#define EAI_FAIL     4
#define EAI_FAMILY   5
#define EAI_MEMORY   6
#define EAI_NONAME   8
#define EAI_SERVICE  9
#define EAI_SYSTEM   11
#define EAI_OVERFLOW 14

#define NI_MAXHOST     1025
#define NI_MAXSERV     32
#define NI_NUMERICHOST 0x02
#define NI_NUMERICSERV 0x08

int getaddrinfo(const char *node, const char *service, const struct addrinfo *hints,
                struct addrinfo **res);
void freeaddrinfo(struct addrinfo *ai);
const char *gai_strerror(int err);
int getnameinfo(const struct sockaddr *sa, socklen_t salen, char *host, size_t hostlen,
                char *serv, size_t servlen, int flags);
unsigned if_nametoindex(const char *name);

/* ---- signals ---- */
#define SIGHUP      SIGUSR3   /* real, deliverable OS/2 signal flag */
#define SIGPIPE     13        /* never raised on OS/2 */
#define SIG_BLOCK   1
#define SIG_UNBLOCK 2
#define SIG_SETMASK 3
#define SA_RESTART  0
typedef unsigned long sigset_t;
struct sigaction
{
    void   (*sa_handler)(int);
    sigset_t sa_mask;
    int      sa_flags;
};
int sigaction(int sig, const struct sigaction *act, struct sigaction *old);
int sigprocmask(int how, const sigset_t *set, sigset_t *old);
int sigfillset(sigset_t *set);
int sigemptyset(sigset_t *set);

/* ---- processes ---- */
#define WNOHANG 1
#define WIFEXITED(s)   (((s) & 0xff) == 0)
#define WEXITSTATUS(s) (((s) >> 8) & 0xff)
#define WIFSIGNALED(s) (((s) & 0xff) != 0)
#define WTERMSIG(s)    ((s) & 0x7f)
pid_t waitpid(pid_t pid, int *status, int options);
int daemon(int nochdir, int noclose);

/* Run argv[0]; returns a wait()-style status (or a pid when nowait), -1 if it
 * could not be started. */
int ovpn_os2_spawn(char *const *argv, char *const *envp, bool nowait);

/* true if name is not an OS/2 character device (CON, NUL, ...) */
bool ovpn_os2_safe_filename(const char *name);
/* Read a line from the console, optionally without echo. */
bool ovpn_os2_getline(const char *prompt, bool echo, char *buf, int cap);
/* Initialise the socket library; false if TCP/IP is not running. */
bool ovpn_os2_init(void);
/* true in the background copy that daemon() starts; it inherits the open --log file */
bool ovpn_os2_is_daemon(void);
int ovpn_os2_set_nonblock(int sd);
/* IPv4 default gateway, host byte order.  iface must hold 16 bytes. */
bool ovpn_os2_default_gateway(uint32_t *gw, uint32_t *mask, char *iface);
/* Addresses of all interfaces, host byte order.  Returns how many, or -1. */
int ovpn_os2_local_addrs(uint32_t *out, int max, int skip_if);
int ovpn_os2_flush_arp(const char *iface);
/* A connected pair of local stream sockets */
bool ovpn_os2_socketpair(int sd[2]);

struct utsname
{
    char sysname[16], nodename[128], release[16], version[16], machine[16];
};
int uname(struct utsname *u);

/* ---- TAP driver (OVPNET$), see tap_os2.c ---- */
/* Returns a selectable socket, or -1.  iface (16 bytes) gets the interface name, or "". */
int  ovpn_os2_tap_open(bool tun, char *iface, unsigned long *os2rc);
int  ovpn_os2_tap_index(void);
/* Netmask that puts both ends of a point-to-point link on one subnet, or 0 */
uint32_t tun_eth_p2p_mask(uint32_t a, uint32_t b);
void ovpn_os2_tap_close(void);
int  ovpn_os2_tap_read(uint8_t *buf, int len);
int  ovpn_os2_tap_write(const uint8_t *buf, int len);

/* ---- misc ---- */
#ifndef R_OK
#define R_OK 4
#define W_OK 2
#define X_OK 1
#define F_OK 0
#endif
#ifndef PATH_MAX
#define PATH_MAX 260
#endif
size_t strnlen(const char *s, size_t max);
#define O_NOFOLLOW 0      /* no symbolic links */
#define res_init()   ((void)0)     /* the resolver rereads RESOLV2 itself */
#define MSG_NOSIGNAL 0
#define random       rand
#define srandom      srand
#define bzero(p, n)  memset((p), 0, (n))

/* ---- wrappers: same calls, but failures land in errno ---- */
int     ovpn_os2_socket(int, int, int);
int     ovpn_os2_accept(int, struct sockaddr *, int *);
int     ovpn_os2_bind(int, const struct sockaddr *, int);
int     ovpn_os2_connect(int, const struct sockaddr *, int);
int     ovpn_os2_listen(int, int);
int     ovpn_os2_shutdown(int, int);
int     ovpn_os2_getsockname(int, struct sockaddr *, int *);
int     ovpn_os2_getpeername(int, struct sockaddr *, int *);
int     ovpn_os2_getsockopt(int, int, int, void *, int *);
int     ovpn_os2_setsockopt(int, int, int, const void *, int);
ssize_t ovpn_os2_recv(int, void *, size_t, int);
ssize_t ovpn_os2_recvfrom(int, void *, size_t, int, struct sockaddr *, int *);
ssize_t ovpn_os2_send(int, const void *, size_t, int);
ssize_t ovpn_os2_sendto(int, const void *, size_t, int, const struct sockaddr *, int);
int     ovpn_os2_select(int, fd_set *, fd_set *, fd_set *, struct timeval *);
int     ovpn_os2_soclose(int);
int     ovpn_os2_gettimeofday(struct timeval *, void *);
char   *ovpn_os2_strerror(int);
int     ovpn_os2_inet_pton(int, const char *, void *);
const char *ovpn_os2_inet_ntop(int, const void *, char *, size_t);

#ifndef OVPN_OS2_IMPL
#define socket       ovpn_os2_socket
#define accept       ovpn_os2_accept
#define bind         ovpn_os2_bind
#define connect      ovpn_os2_connect
#define listen       ovpn_os2_listen
#define shutdown     ovpn_os2_shutdown
#define getsockname  ovpn_os2_getsockname
#define getpeername  ovpn_os2_getpeername
#define getsockopt   ovpn_os2_getsockopt
#define setsockopt   ovpn_os2_setsockopt
#define recv         ovpn_os2_recv
#define recvfrom     ovpn_os2_recvfrom
#define send         ovpn_os2_send
#define sendto       ovpn_os2_sendto
#define select       ovpn_os2_select
#define gettimeofday ovpn_os2_gettimeofday
#undef  strerror
#define strerror     ovpn_os2_strerror
#define inet_pton    ovpn_os2_inet_pton
#define inet_ntop    ovpn_os2_inet_ntop
#endif

#endif /* OVPN_OS2_H */
