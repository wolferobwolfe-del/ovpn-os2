/* ovpn_os2.c - OS/2 implementations of what ovpn_os2.h declares */
#define INCL_DOSPROCESS
#define INCL_DOSERRORS
#define INCL_DOSMISC
#define INCL_DOSDATETIME
#define INCL_DOSMODULEMGR
#include <os2.h>
#ifndef OVPN_OS2_IMPL
#error "compile with -dOVPN_OS2_IMPL, or the wrappers call themselves"
#endif
#include "ovpn_os2.h"
#include <ctype.h>
#include <process.h>
#include <conio.h>
#include <sys/timeb.h>
#include <net/route.h>
#include <net/if_arp.h>
#include <direct.h>
#include <dos.h>
#include "dlfcn.h"

extern char **environ;

#define DAEMON_VAR "OVPN_OS2_DAEMON"    /* set for the copy that daemon() starts */

/* ================= errno translation ================= */

/* sock_errno() codes are 10000 + the BSD number.  Those with a C library
 * equivalent become that; the rest keep their number (see ovpn_os2.h). */
static int
map_sockerr(int e)
{
    if (e > 0 && e <= 100)      /* raw BSD number, as SO_ERROR may give */
    {
        e += 10000;
    }
    switch (e)
    {
        case 10001: return EPERM;
        case 10002: return ENOENT;
        case 10004: return EINTR;
        case 10005: return EIO;
        case 10006: return ENXIO;
        case 10009: return EBADF;
        case 10012: return ENOMEM;
        case 10013: return EACCES;
        case 10014: return EFAULT;
        case 10016: return EBUSY;
        case 10022: return EINVAL;
        case 10023: return ENFILE;
        case 10024: return EMFILE;
        case 10032: return EPIPE;
        case 10035: return EAGAIN;
        case 10078: return ENOSYS;
        default:    return e;
    }
}

static int
chk(int rc)
{
    if (rc < 0)
    {
        errno = map_sockerr(sock_errno());
    }
    return rc;
}

char *
ovpn_os2_strerror(int e)
{
    return e >= 10000 ? sock_strerror(e) : strerror(e);
}

int ovpn_os2_socket(int d, int t, int p) { return chk(socket(d, t, p)); }
int ovpn_os2_accept(int s, struct sockaddr *a, int *l) { return chk(accept(s, a, l)); }
int ovpn_os2_bind(int s, const struct sockaddr *a, int l) { return chk(bind(s, a, l)); }
int ovpn_os2_connect(int s, const struct sockaddr *a, int l) { return chk(connect(s, a, l)); }
int ovpn_os2_listen(int s, int n) { return chk(listen(s, n)); }
int ovpn_os2_shutdown(int s, int h) { return chk(shutdown(s, h)); }
int ovpn_os2_getsockname(int s, struct sockaddr *a, int *l) { return chk(getsockname(s, a, l)); }
int ovpn_os2_getpeername(int s, struct sockaddr *a, int *l) { return chk(getpeername(s, a, l)); }
int ovpn_os2_setsockopt(int s, int l, int o, const void *v, int n) { return chk(setsockopt(s, l, o, v, n)); }
ssize_t ovpn_os2_recv(int s, void *b, size_t n, int f) { return chk(recv(s, b, n, f)); }
ssize_t ovpn_os2_recvfrom(int s, void *b, size_t n, int f, struct sockaddr *a, int *l) { return chk(recvfrom(s, b, n, f, a, l)); }
ssize_t ovpn_os2_send(int s, const void *b, size_t n, int f) { return chk(send(s, b, n, f)); }
ssize_t ovpn_os2_sendto(int s, const void *b, size_t n, int f, const struct sockaddr *a, int l) { return chk(sendto(s, b, n, f, a, l)); }
int ovpn_os2_soclose(int s) { return chk(soclose(s)); }

int
ovpn_os2_getsockopt(int s, int l, int o, void *v, int *n)
{
    int rc = chk(getsockopt(s, l, o, v, n));
    if (rc == 0 && l == SOL_SOCKET && o == SO_ERROR && v && *(int *)v)
    {
        *(int *)v = map_sockerr(*(int *)v);
    }
    return rc;
}

int
ovpn_os2_select(int n, fd_set *r, fd_set *w, fd_set *x, struct timeval *tv)
{
    /* the stack rejects a select() with nothing to wait for */
    if ((!r || !r->fd_count) && (!w || !w->fd_count) && (!x || !x->fd_count))
    {
        if (!tv)
        {
            errno = EINVAL;
            return -1;
        }
        if (DosSleep(tv->tv_sec * 1000 + (tv->tv_usec + 999) / 1000) == ERROR_INTERRUPT)
        {
            errno = EINTR;
            return -1;
        }
        return 0;
    }
    return chk(select(n, r, w, x, tv));
}

int
ovpn_os2_set_nonblock(int sd)
{
    int on = 1;
    return chk(ioctl(sd, FIONBIO, (char *)&on));
}

/* Same clock as time(), so the two never disagree. */
int
ovpn_os2_gettimeofday(struct timeval *tv, void *tz)
{
    struct timeb t;
    (void)tz;
    ftime(&t);
    tv->tv_sec = (long)t.time;
    tv->tv_usec = (long)t.millitm * 1000L;
    return 0;
}

static char start_dir[PATH_MAX];
static bool is_daemon_child;

bool
ovpn_os2_init(void)
{
    getcwd(start_dir, sizeof(start_dir));
    if (getenv(DAEMON_VAR))
    {
        is_daemon_child = true;
        putenv(DAEMON_VAR "=");
    }
    return sock_init() == 0;
}

/* ================= addresses ================= */

const struct in6_addr in6addr_any = { { { 0 } } };

static bool
parse_v4(const char *s, uint8_t *out)
{
    int i;
    for (i = 0; i < 4; ++i)
    {
        unsigned v = 0, digits = 0;
        while (*s >= '0' && *s <= '9')
        {
            v = v * 10 + (*s++ - '0');
            if (++digits > 3 || v > 255)
            {
                return false;
            }
        }
        if (!digits || (i < 3 && *s++ != '.'))
        {
            return false;
        }
        out[i] = (uint8_t)v;
    }
    return *s == '\0';
}

static bool
parse_v6(const char *s, uint8_t *out)
{
    uint8_t buf[16];
    int n = 0, gap = -1;

    memset(buf, 0, sizeof(buf));
    if (*s == ':')
    {
        if (*++s != ':')
        {
            return false;
        }
    }
    while (*s)
    {
        const char *start = s;
        unsigned v = 0;
        int digits = 0;

        if (*s == ':')
        {
            if (gap >= 0)
            {
                return false;
            }
            gap = n;
            if (!*++s)
            {
                break;
            }
            continue;
        }
        while (isxdigit((unsigned char)*s))
        {
            int c = tolower((unsigned char)*s++);
            v = (v << 4) | (c <= '9' ? c - '0' : c - 'a' + 10);
            if (++digits > 4)
            {
                return false;
            }
        }
        if (*s == '.')
        {
            if (n > 12 || !parse_v4(start, buf + n))
            {
                return false;
            }
            n += 4;
            break;
        }
        if (!digits || n > 14)
        {
            return false;
        }
        buf[n++] = (uint8_t)(v >> 8);
        buf[n++] = (uint8_t)v;
        if (*s == ':')
        {
            if (!*++s)
            {
                return false;
            }
        }
        else if (*s)
        {
            return false;
        }
    }
    if (gap >= 0)
    {
        if (n > 14)
        {
            return false;
        }
        memmove(buf + 16 - (n - gap), buf + gap, n - gap);
        memset(buf + gap, 0, 16 - n);
    }
    else if (n != 16)
    {
        return false;
    }
    memcpy(out, buf, 16);
    return true;
}

int
ovpn_os2_inet_pton(int af, const char *src, void *dst)
{
    uint8_t tmp[16];
    if (af == AF_INET)
    {
        if (!parse_v4(src, tmp))
        {
            return 0;
        }
        memcpy(dst, tmp, 4);
        return 1;
    }
    if (af == AF_INET6)
    {
        return parse_v6(src, dst) ? 1 : 0;
    }
    errno = EAFNOSUPPORT;
    return -1;
}

const char *
ovpn_os2_inet_ntop(int af, const void *src, char *dst, size_t size)
{
    const uint8_t *b = src;
    char tmp[INET6_ADDRSTRLEN];
    char *p = tmp;

    if (af == AF_INET)
    {
        sprintf(tmp, "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    }
    else if (af == AF_INET6)
    {
        unsigned w[8];
        int i, best = -1, bestlen = 1;
        for (i = 0; i < 8; ++i)
        {
            w[i] = (b[2 * i] << 8) | b[2 * i + 1];
        }
        for (i = 0; i < 8; ++i)
        {
            int j = i;
            while (j < 8 && !w[j])
            {
                ++j;
            }
            if (j - i > bestlen)
            {
                best = i;
                bestlen = j - i;
            }
            if (j > i)
            {
                i = j;
            }
        }
        *p = '\0';
        for (i = 0; i < 8; ++i)
        {
            if (i == best)
            {
                p += sprintf(p, "::");
                i += bestlen - 1;
                continue;
            }
            if (i && !(best >= 0 && i == best + bestlen))
            {
                *p++ = ':';
            }
            if (i == 6 && best == 0 && (bestlen == 6 || (bestlen == 5 && w[5] == 0xffff)))
            {
                p += sprintf(p, "%u.%u.%u.%u", b[12], b[13], b[14], b[15]);
                break;
            }
            p += sprintf(p, "%x", w[i]);
        }
    }
    else
    {
        errno = EAFNOSUPPORT;
        return NULL;
    }
    if (strlen(tmp) >= size)
    {
        errno = ENOSPC;
        return NULL;
    }
    return strcpy(dst, tmp);
}

static struct addrinfo *
mk_ai(int family, const void *addr, int port, int socktype, int proto)
{
    /* one block, so freeaddrinfo() is a plain list free */
    struct addrinfo *ai = calloc(1, sizeof(*ai) + sizeof(struct sockaddr_storage));
    if (!ai)
    {
        return NULL;
    }
    ai->ai_family = family;
    ai->ai_socktype = socktype;
    ai->ai_protocol = proto;
    ai->ai_addr = (struct sockaddr *)(ai + 1);
    if (family == AF_INET)
    {
        struct sockaddr_in *s = (struct sockaddr_in *)ai->ai_addr;
        s->sin_len = sizeof(*s);
        s->sin_family = AF_INET;
        s->sin_port = htons((u_short)port);
        memcpy(&s->sin_addr, addr, 4);
        ai->ai_addrlen = sizeof(*s);
    }
    else
    {
        struct sockaddr_in6 *s = (struct sockaddr_in6 *)ai->ai_addr;
        s->sin6_len = sizeof(*s);
        s->sin6_family = AF_INET6;
        s->sin6_port = htons((u_short)port);
        memcpy(&s->sin6_addr, addr, 16);
        ai->ai_addrlen = sizeof(*s);
    }
    return ai;
}

int
getaddrinfo(const char *node, const char *service, const struct addrinfo *hints,
            struct addrinfo **res)
{
    int flags = hints ? hints->ai_flags : 0;
    int family = hints ? hints->ai_family : AF_UNSPEC;
    int type = hints ? hints->ai_socktype : 0;
    int proto = hints ? hints->ai_protocol : 0;
    int port = 0;
    uint8_t a[16];
    struct addrinfo *head = NULL, **tail = &head;

    *res = NULL;
    if (family != AF_UNSPEC && family != AF_INET && family != AF_INET6)
    {
        return EAI_FAMILY;
    }
    if (!node && !service)
    {
        return EAI_NONAME;
    }
    if (!type)
    {
        type = proto == IPPROTO_UDP ? SOCK_DGRAM : SOCK_STREAM;
    }
    if (!proto && type != SOCK_RAW)
    {
        proto = type == SOCK_DGRAM ? IPPROTO_UDP : IPPROTO_TCP;
    }
    if (service && *service)
    {
        char *end;
        long v = strtol(service, &end, 10);
        if (!*end)
        {
            if (v < 0 || v > 65535)
            {
                return EAI_SERVICE;
            }
            port = (int)v;
        }
        else
        {
            struct servent *se = getservbyname(service, type == SOCK_DGRAM ? "udp" : "tcp");
            if (!se)
            {
                return EAI_SERVICE;
            }
            port = ntohs((u_short)se->s_port);
        }
    }

    if (!node)
    {
        memset(a, 0, sizeof(a));
        if (family == AF_INET6)
        {
            a[15] = (flags & AI_PASSIVE) ? 0 : 1;
        }
        else
        {
            family = AF_INET;
            if (!(flags & AI_PASSIVE))
            {
                a[0] = 127;
                a[3] = 1;
            }
        }
        head = mk_ai(family, a, port, type, proto);
        *res = head;
        return head ? 0 : EAI_MEMORY;
    }
    if (parse_v4(node, a))
    {
        if (family == AF_INET6)
        {
            return EAI_NONAME;
        }
        *res = mk_ai(AF_INET, a, port, type, proto);
        return *res ? 0 : EAI_MEMORY;
    }
    if (parse_v6(node, a))
    {
        if (family == AF_INET)
        {
            return EAI_NONAME;
        }
        *res = mk_ai(AF_INET6, a, port, type, proto);
        return *res ? 0 : EAI_MEMORY;
    }
    if ((flags & AI_NUMERICHOST) || family == AF_INET6)
    {
        return EAI_NONAME;      /* the OS/2 resolver only returns A records */
    }
    {
        struct hostent *he = gethostbyname(node);
        int i;
        if (!he)
        {
            return h_errno == TRY_AGAIN ? EAI_AGAIN : EAI_NONAME;
        }
        if (he->h_addrtype != AF_INET || he->h_length != 4)
        {
            return EAI_NONAME;
        }
        for (i = 0; he->h_addr_list[i]; ++i)
        {
            *tail = mk_ai(AF_INET, he->h_addr_list[i], port, type, proto);
            if (!*tail)
            {
                freeaddrinfo(head);
                return EAI_MEMORY;
            }
            tail = &(*tail)->ai_next;
        }
    }
    *res = head;
    return head ? 0 : EAI_NONAME;
}

void
freeaddrinfo(struct addrinfo *ai)
{
    while (ai)
    {
        struct addrinfo *n = ai->ai_next;
        free(ai);
        ai = n;
    }
}

const char *
gai_strerror(int e)
{
    switch (e)
    {
        case 0:            return "Success";
        case EAI_AGAIN:    return "Temporary failure in name resolution";
        case EAI_BADFLAGS: return "Bad value for ai_flags";
        case EAI_FAIL:     return "Non-recoverable failure in name resolution";
        case EAI_FAMILY:   return "Address family not supported";
        case EAI_MEMORY:   return "Memory allocation failure";
        case EAI_NONAME:   return "Name or service not known (OS/2 resolves IPv4 addresses only)";
        case EAI_SERVICE:  return "Service not known";
        case EAI_OVERFLOW: return "Argument buffer overflow";
        default:           return "Name resolution error";
    }
}

/* numeric output only, which is all OpenVPN asks for */
int
getnameinfo(const struct sockaddr *sa, socklen_t salen, char *host, size_t hostlen,
            char *serv, size_t servlen, int flags)
{
    const void *addr;
    int port;
    (void)salen;
    (void)flags;
    if (sa->sa_family == AF_INET)
    {
        addr = &((const struct sockaddr_in *)sa)->sin_addr;
        port = ntohs(((const struct sockaddr_in *)sa)->sin_port);
    }
    else if (sa->sa_family == AF_INET6)
    {
        addr = &((const struct sockaddr_in6 *)sa)->sin6_addr;
        port = ntohs(((const struct sockaddr_in6 *)sa)->sin6_port);
    }
    else
    {
        return EAI_FAMILY;
    }
    if (host && hostlen && !ovpn_os2_inet_ntop(sa->sa_family, addr, host, hostlen))
    {
        return EAI_OVERFLOW;
    }
    if (serv && servlen && snprintf(serv, servlen, "%d", port) >= (int)servlen)
    {
        return EAI_OVERFLOW;
    }
    return 0;
}

unsigned
if_nametoindex(const char *name)
{
    (void)name;
    return 0;
}

/* Default route from the kernel tables (what "netstat -r" / "netstat -a" read). */
bool
ovpn_os2_default_gateway(uint32_t *gw, uint32_t *mask, char *iface)
{
    bool found = false;
    struct rtentries *rt = calloc(1, sizeof(*rt));
    char *at = calloc(1, 65536);
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    int i, n;

    *mask = 0;
    iface[0] = '\0';
    if (rt && at && s >= 0 && os2_ioctl(s, SIOSTATRT, (char *)rt, sizeof(*rt)) >= 0)
    {
        n = rt->hostcount + rt->netcount;
        for (i = 0; i < n && i < RTENTRY_COUNT; ++i)
        {
            const struct ortentry *e = &rt->rttable[i];
            const struct sockaddr_in *d = (const struct sockaddr_in *)&e->rt_dst;
            const struct sockaddr_in *g = (const struct sockaddr_in *)&e->rt_gateway;
            if (d->sin_addr.s_addr == 0 && (e->rt_flags & RTF_GATEWAY) && (e->rt_flags & RTF_UP))
            {
                *gw = ntohl(g->sin_addr.s_addr);
                found = true;
                break;
            }
        }
    }
    if (found && os2_ioctl(s, SIOSTATAT, at, 65535) >= 0)
    {
        const struct statatreq *a = (const struct statatreq *)(at + 2);
        n = *(short *)at;
        for (i = 0; i < n && (const char *)(a + i + 1) <= at + 65536; ++i)
        {
            uint32_t m = ntohl(a[i].mask);
            if (m && (ntohl(a[i].addr) & m) == (*gw & m))
            {
                *mask = m;
                if (a[i].interface >= 0 && a[i].interface < 8)
                {
                    sprintf(iface, "lan%d", a[i].interface);
                }
                break;
            }
        }
    }
    if (s >= 0)
    {
        soclose(s);
    }
    free(at);
    free(rt);
    return found;
}

/* The addresses of all interfaces, network byte order turned into host order,
 * except those of the interface with number skip_if (-1: none). */
int
ovpn_os2_local_addrs(uint32_t *out, int max, int skip_if)
{
    char *at = calloc(1, 65536);
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    int i, j, n, found = -1;

    if (at && s >= 0 && os2_ioctl(s, SIOSTATAT, at, 65535) >= 0)
    {
        const struct statatreq *a = (const struct statatreq *)(at + 2);
        n = *(short *)at;
        found = 0;
        for (i = 0; i < n && found < max && (const char *)(a + i + 1) <= at + 65536; ++i)
        {
            uint32_t ip = ntohl(a[i].addr);
            for (j = 0; j < found && out[j] != ip; ++j)
            {
            }
            if (ip && j == found && a[i].interface != skip_if)
            {
                out[found++] = ip;
            }
        }
    }
    if (s >= 0)
    {
        soclose(s);
    }
    free(at);
    return found;
}

/* What SIOSTATARP returns on TCP/IP 4.3: struct oarptab of <netinet/if_ether.h>
 * lacks the local address.  An entry with address 0 ends the table. */
#pragma pack(push, 1)
struct arp_entry
{
    uint32_t addr, local;
    uint8_t mac[6], timer, flags;
    uint32_t hold;
    uint16_t rcf, rseg[8];
    uint32_t millisec;
    uint16_t interface;                 /* lan0 is 1 */
};
#pragma pack(pop)

/* Forget the hardware addresses TCP/IP has learned on interface lanN.  A tap
 * server gets a new one when it restarts, and frames to the old one are lost.
 * Entries made by hand (arp -s) stay.  Returns the number removed. */
int
ovpn_os2_flush_arp(const char *iface)
{
    struct arp_entry *t;
    int s, i, removed = 0;

    if (strnicmp(iface, "lan", 3) || !isdigit((unsigned char)iface[3]))
    {
        return 0;
    }
    t = calloc(1, 65536);
    s = socket(AF_INET, SOCK_DGRAM, 0);
    if (t && s >= 0 && os2_ioctl(s, SIOSTATARP, (char *)t, 65535) >= 0)
    {
        for (i = 0; i < 65535 / (int)sizeof(*t) && t[i].addr; ++i)
        {
            struct arpreq req;
            struct sockaddr_in *a = (struct sockaddr_in *)&req.arp_pa;
            if (t[i].interface != atoi(iface + 3) + 1 || (t[i].flags & ATF_PERM))
            {
                continue;
            }
            memset(&req, 0, sizeof(req));
            a->sin_len = sizeof(*a);
            a->sin_family = AF_INET;
            a->sin_addr.s_addr = t[i].addr;
            req.arp_ha.sa_len = sizeof(req.arp_ha);
            req.arp_ha.sa_family = AF_UNSPEC;
            if (os2_ioctl(s, SIOCDARP, (char *)&req, sizeof(req)) >= 0)
            {
                ++removed;
            }
        }
    }
    if (s >= 0)
    {
        soclose(s);
    }
    free(t);
    return removed;
}

/* ================= signals ================= */

#define NSIGS 32
static void (*volatile sig_user[NSIGS])(int);
static volatile sigset_t sig_blocked, sig_pending;

static void
sig_trampoline(int sig)
{
    int s = (sig == SIGBREAK) ? SIGTERM : sig;
    signal(sig, sig_trampoline);        /* Watcom resets to SIG_DFL on delivery */
    if (sig_blocked & (1UL << s))
    {
        sig_pending |= 1UL << s;
    }
    else if (sig_user[s])
    {
        sig_user[s](s);
    }
}

int
sigaction(int sig, const struct sigaction *act, struct sigaction *old)
{
    if (sig <= 0 || sig >= NSIGS)
    {
        errno = EINVAL;
        return -1;
    }
    if (old)
    {
        memset(old, 0, sizeof(*old));
        old->sa_handler = sig_user[sig] ? sig_user[sig] : (void (*)(int))SIG_DFL;
    }
    if (!act || sig == SIGPIPE)
    {
        return 0;
    }
    if (act->sa_handler == SIG_IGN || act->sa_handler == SIG_DFL)
    {
        sig_user[sig] = NULL;
        signal(sig, act->sa_handler);
    }
    else
    {
        sig_user[sig] = act->sa_handler;
        signal(sig, sig_trampoline);
        if (sig == SIGTERM)
        {
            signal(SIGBREAK, sig_trampoline);
        }
    }
    return 0;
}

int
sigprocmask(int how, const sigset_t *set, sigset_t *old)
{
    int s;
    if (old)
    {
        *old = sig_blocked;
    }
    if (set)
    {
        switch (how)
        {
            case SIG_BLOCK:   sig_blocked |= *set; break;
            case SIG_UNBLOCK: sig_blocked &= ~*set; break;
            default:          sig_blocked = *set; break;
        }
        for (s = 1; s < NSIGS; ++s)
        {
            if ((sig_pending & (1UL << s)) && !(sig_blocked & (1UL << s)))
            {
                sig_pending &= ~(1UL << s);
                if (sig_user[s])
                {
                    sig_user[s](s);
                }
            }
        }
    }
    return 0;
}

int sigfillset(sigset_t *s) { *s = ~0UL; return 0; }
int sigemptyset(sigset_t *s) { *s = 0; return 0; }

/* ================= processes ================= */

bool
ovpn_os2_is_daemon(void)
{
    return is_daemon_child;
}

/*
 * No fork() on OS/2.  Start this program again with the same command line, in
 * the background and in the directory it was first started from, and leave.
 * In that second copy, daemon() just returns.
 */
int
daemon(int nochdir, int noclose)
{
    static char exe[_MAX_PATH], args[_MAX_PATH + 4096], fail[_MAX_PATH];
    RESULTCODES rc;
    APIRET r;
    size_t n, len = 1;
    char *block, *p;
    int i;

    (void)nochdir;
    (void)noclose;
    if (is_daemon_child)
    {
        return 0;
    }

    _cmdname(exe);
    n = strlen(exe) + 1;
    memcpy(args, exe, n);
    _bgetcmd(args + n, 4096);               /* "exe\0arguments\0\0" */

    for (i = 0; environ[i]; ++i)
    {
        len += strlen(environ[i]) + 1;
    }
    block = p = calloc(1, len + sizeof(DAEMON_VAR "=1"));
    if (!block)
    {
        return -1;
    }
    for (i = 0; environ[i]; ++i)
    {
        strcpy(p, environ[i]);
        p += strlen(p) + 1;
    }
    strcpy(p, DAEMON_VAR "=1");

    if (start_dir[0])
    {
        unsigned drives;
        _dos_setdrive(toupper(start_dir[0]) - 'A' + 1, &drives);
        chdir(start_dir);                   /* before any --cd */
    }
    fflush(NULL);
    r = DosExecPgm(fail, sizeof(fail), EXEC_BACKGROUND, (PCSZ)args, (PCSZ)block, &rc, (PCSZ)exe);
    free(block);
    if (r)
    {
        errno = r == ERROR_NOT_ENOUGH_MEMORY ? ENOMEM : ENOEXEC;
        return -1;
    }
    printf("OpenVPN continues in the background, process %lu\n", (unsigned long)rc.codeTerminate);
    fflush(NULL);
    _exit(0);
    return -1;
}

/* ================= plug-in DLLs ================= */

static char dl_msg[_MAX_PATH + 64];

void *
dlopen(const char *file, int mode)
{
    char path[_MAX_PATH], fail[_MAX_PATH] = "";
    HMODULE h = 0;
    APIRET rc;
    char *p;

    (void)mode;
    if (!_fullpath(path, file, sizeof(path)))   /* or DosLoadModule searches LIBPATH */
    {
        strcpy(dl_msg, "path too long");
        return NULL;
    }
    for (p = path; *p; ++p)
    {
        if (*p == '/')
        {
            *p = '\\';
        }
    }
    rc = DosLoadModule((PSZ)fail, sizeof(fail), (PCSZ)path, &h);
    if (rc)
    {
        sprintf(dl_msg, "DosLoadModule error %lu (%.200s)", (unsigned long)rc, fail);
        return NULL;
    }
    return (void *)h;
}

void *
dlsym(void *handle, const char *name)
{
    char under[128];
    PFN f = NULL;
    APIRET rc = DosQueryProcAddr((HMODULE)handle, 0, (PCSZ)name, &f);
    if (rc)
    {
        _snprintf(under, sizeof(under) - 1, "_%s", name);
        under[sizeof(under) - 1] = 0;
        rc = DosQueryProcAddr((HMODULE)handle, 0, (PCSZ)under, &f);
    }
    if (rc)
    {
        sprintf(dl_msg, "DosQueryProcAddr error %lu", (unsigned long)rc);
        return NULL;
    }
    return (void *)f;
}

int
dlclose(void *handle)
{
    return DosFreeModule((HMODULE)handle) ? -1 : 0;
}

const char *
dlerror(void)
{
    return dl_msg;
}

pid_t
waitpid(pid_t pid, int *status, int options)
{
    RESULTCODES rc;
    PID got = 0;
    APIRET r = DosWaitChild(DCWA_PROCESS, (options & WNOHANG) ? DCWW_NOWAIT : DCWW_WAIT,
                            &rc, &got, (PID)pid);
    if (r == ERROR_CHILD_NOT_COMPLETE)
    {
        return 0;
    }
    if (r)
    {
        errno = ECHILD;
        return -1;
    }
    if (status)
    {
        *status = rc.codeTerminate == TC_EXIT ? (int)((rc.codeResult & 0xff) << 8) : 1;
    }
    return (pid_t)got;
}

/* Quote one argument by the C runtime's rules.  Watcom's spawn joins argv
 * with bare spaces, so without this an argument with a space would split. */
static char *
quote_arg(const char *a)
{
    static const char plain[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                "0123456789_-./:\\=,@+";
    size_t n = strlen(a), bs = 0;
    char *q = malloc(2 * n + 3), *p = q;
    if (!q)
    {
        return NULL;
    }
    if (n && strspn(a, plain) == n)
    {
        return strcpy(q, a);
    }
    *p++ = '"';
    for (; *a; ++a)
    {
        if (*a == '\\')
        {
            ++bs;
        }
        else
        {
            if (*a == '"')
            {
                while (bs--)
                {
                    *p++ = '\\';
                }
                *p++ = '\\';
            }
            bs = 0;
        }
        *p++ = *a;
    }
    while (bs--)
    {
        *p++ = '\\';
    }
    *p++ = '"';
    *p = '\0';
    return q;
}

int
ovpn_os2_spawn(char *const *argv, char *const *envp, bool nowait)
{
    /* A script gets OpenVPN's variables plus what OS/2 tools need to start. */
    static const char *const keep[] = { "PATH", "COMSPEC", "OS2_SHELL", "ETC", "HOSTNAME", "TMP",
                                        "TEMP", "HOME", "USER", "DPATH", "TZ", NULL };
    int i, n = 0, e = 0, copied = 0, ret = -1;
    char **av, **ev;
    const char *ext, *prog = argv[0];
    bool batch;

    while (argv[n])
    {
        ++n;
    }
    while (envp && envp[e])
    {
        ++e;
    }
    av = calloc(n + 3, sizeof(char *)); /* room for CMD.EXE /c */
    ev = calloc(e + sizeof(keep) / sizeof(keep[0]) + 1, sizeof(char *));
    if (!av || !ev)
    {
        goto done;
    }

    ext = strrchr(argv[0], '.');
    batch = ext && (!stricmp(ext, ".cmd") || !stricmp(ext, ".bat"));
    for (i = 0; i < n; ++i)
    {
        /* CMD.EXE has no way to escape these inside quotes, and arguments can
         * come from the peer (certificate names), so refuse. */
        if (batch && i && strpbrk(argv[i], "\"%\r\n"))
        {
            errno = EINVAL;
            goto done;
        }
        av[i] = quote_arg(argv[i]);
        if (!av[i])
        {
            goto done;
        }
    }

    for (i = 0; i < e; ++i)
    {
        ev[i] = envp[i];
        if (batch)
        {
            /* CMD.EXE and REXX only find names in capitals */
            char *p = strdup(envp[i]);
            if (!p)
            {
                goto done;
            }
            ev[i] = p;
            ++copied;
            for (; *p && *p != '='; ++p)
            {
                *p = (char)toupper((unsigned char)*p);
            }
        }
    }
    for (i = 0; keep[i]; ++i)
    {
        size_t len = strlen(keep[i]);
        int j;
        for (j = 0; j < e; ++j)
        {
            if (!strnicmp(envp[j], keep[i], len) && envp[j][len] == '=')
            {
                break;
            }
        }
        if (j < e)
        {
            continue;
        }
        for (j = 0; environ[j]; ++j)
        {
            if (!strnicmp(environ[j], keep[i], len) && environ[j][len] == '=')
            {
                int k = 0;
                while (ev[k])
                {
                    ++k;
                }
                ev[k] = environ[j];
                break;
            }
        }
    }

    /* Watcom's spawn starts a script with our own environment instead of ev,
     * so start CMD.EXE ourselves. */
    if (batch)
    {
        const char *shell = getenv("COMSPEC");
        char *p;
        prog = shell ? shell : "cmd.exe";
        for (p = av[0]; *p; ++p)
        {
            if (*p == '/')
            {
                *p = '\\';      /* CMD.EXE takes a slash for a switch */
            }
        }
        if (av[0][0] == '"')
        {
            /* CMD.EXE strips the first and the last quote of the command */
            char *first = malloc(strlen(av[0]) + 2), *last;
            if (!first)
            {
                goto done;
            }
            sprintf(first, "\"%s", av[0]);
            free(av[0]);
            av[0] = first;
            last = realloc(av[n - 1], strlen(av[n - 1]) + 2);
            if (!last)
            {
                goto done;
            }
            strcat(last, "\"");
            av[n - 1] = last;
        }
        memmove(av + 2, av, n * sizeof(char *));
        av[0] = strdup(prog);
        av[1] = strdup("/c");
        n += 2;
        if (!av[0] || !av[1])
        {
            goto done;
        }
    }

    fflush(NULL);
    ret = spawnvpe(nowait ? P_NOWAIT : P_WAIT, prog, (const char *const *)av,
                   (const char *const *)ev);
    if (ret != -1 && !nowait)
    {
        ret = (ret & 0xff) << 8;
    }

done:
    if (av)
    {
        for (i = 0; i < n; ++i)
        {
            free(av[i]);
        }
    }
    while (copied)
    {
        free(ev[--copied]);
    }
    free(av);
    free(ev);
    return ret;
}

int
uname(struct utsname *u)
{
    ULONG v[2] = { 0, 0 };
    memset(u, 0, sizeof(*u));
    strcpy(u->sysname, "OS/2");
    strcpy(u->machine, "i386");
    DosQuerySysInfo(QSV_VERSION_MAJOR, QSV_VERSION_MINOR, v, sizeof(v));
    sprintf(u->release, "%lu", (unsigned long)v[0]);
    sprintf(u->version, "%lu", (unsigned long)v[1]);
    gethostname(u->nodename, sizeof(u->nodename) - 1);
    return 0;
}

/* ================= files and console ================= */

bool
ovpn_os2_safe_filename(const char *fn)
{
    static const char *const dev[] = { "CON", "NUL", "AUX", "PRN", "CLOCK$", "KBD$", "SCREEN$",
                                       "POINTER$", "MOUSE$", NULL };
    size_t len;
    int i;
    if (!fn || !*fn)
    {
        return false;
    }
    len = strcspn(fn, ".");     /* "con.txt" is still the console */
    for (i = 0; dev[i]; ++i)
    {
        if (len == strlen(dev[i]) && !strnicmp(fn, dev[i], len))
        {
            return false;
        }
    }
    if (len == 4 && (!strnicmp(fn, "COM", 3) || !strnicmp(fn, "LPT", 3)) && isdigit((unsigned char)fn[3]))
    {
        return false;
    }
    return true;
}

bool
ovpn_os2_getline(const char *prompt, bool echo, char *buf, int cap)
{
    int n = 0;

    fputs(prompt, stderr);
    fflush(stderr);
    if (!isatty(0))
    {
        if (!fgets(buf, cap, stdin))
        {
            return false;
        }
        buf[strcspn(buf, "\r\n")] = '\0';
        return true;
    }
    for (;;)
    {
        int c = getch();
        if (c == '\r' || c == '\n')
        {
            break;
        }
        if (c == 3 || c == EOF)
        {
            buf[0] = '\0';
            fputs("\n", stderr);
            return false;
        }
        if (c == 0 || c == 0xE0)
        {
            getch();            /* function key: discard its scan code */
        }
        else if (c == '\b')
        {
            if (n)
            {
                --n;
                if (echo)
                {
                    fputs("\b \b", stderr);
                }
            }
        }
        else if (n < cap - 1)
        {
            buf[n++] = (char)c;
            if (echo)
            {
                fputc(c, stderr);
            }
        }
        fflush(stderr);
    }
    buf[n] = '\0';
    fputs("\n", stderr);
    return true;
}

size_t
strnlen(const char *s, size_t max)
{
    const char *e = memchr(s, 0, max);
    return e ? (size_t)(e - s) : max;
}
