/* SPDX-License-Identifier: GPL-2.0-only */
/* Scout only: just enough of the BSD socket API for OpenTTD's network code to
 * compile as RV32 objects for a size measure. The bare riscv32-esp-elf toolchain
 * has no socket headers; ESP-IDF's lwIP supplies the real ones in a port. */
#ifndef SCOUT_NET_STUB_H
#define SCOUT_NET_STUB_H
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/select.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef uint32_t socklen_t;
typedef uint32_t in_addr_t;
typedef uint16_t in_port_t;
typedef uint8_t sa_family_t;
struct in_addr { in_addr_t s_addr; };
struct in6_addr { uint8_t s6_addr[16]; };
struct sockaddr { sa_family_t sa_family; char sa_data[14]; };
struct sockaddr_in { sa_family_t sin_family; in_port_t sin_port; struct in_addr sin_addr; char sin_zero[8]; };
struct sockaddr_in6 { sa_family_t sin6_family; in_port_t sin6_port; uint32_t sin6_flowinfo; struct in6_addr sin6_addr; uint32_t sin6_scope_id; };
struct sockaddr_storage { sa_family_t ss_family; char pad[27]; };
struct addrinfo { int ai_flags, ai_family, ai_socktype, ai_protocol; socklen_t ai_addrlen; struct sockaddr *ai_addr; char *ai_canonname; struct addrinfo *ai_next; };
struct ifaddrs { struct ifaddrs *ifa_next; char *ifa_name; unsigned ifa_flags; struct sockaddr *ifa_addr, *ifa_netmask, *ifa_broadaddr; };
struct utsname { char sysname[65], nodename[65], release[65], version[65], machine[65]; };
struct linger { int l_onoff, l_linger; };
#define AF_UNSPEC 0
#define AF_INET 2
#define AF_INET6 10
#define PF_INET AF_INET
#define SOCK_STREAM 1
#define SOCK_DGRAM 2
#define IPPROTO_IP 0
#define IPPROTO_TCP 6
#define IPPROTO_UDP 17
#define IPPROTO_IPV6 41
#define IPV6_V6ONLY 26
#define SOL_SOCKET 0xfff
#define SO_REUSEADDR 4
#define SO_REUSEPORT 0x200
#define SO_BROADCAST 0x20
#define SO_ERROR 0x1007
#define SO_KEEPALIVE 8
#define SO_SNDBUF 0x1001
#define SO_RCVBUF 0x1002
#define TCP_NODELAY 1
#define MSG_NOSIGNAL 0x20
#define INADDR_ANY 0u
#define INADDR_LOOPBACK 0x7f000001u
#define INADDR_BROADCAST 0xffffffffu
#define AI_ADDRCONFIG 0x400
#define AI_PASSIVE 1
#define AI_NUMERICHOST 4
#define NI_NUMERICHOST 1
#define NI_MAXHOST 1025
#define INET_ADDRSTRLEN 16
#define INET6_ADDRSTRLEN 46
#define IFF_BROADCAST 2
#define IFF_LOOPBACK 8
#define FIONBIO 0x5421
#define FIONREAD 0x541B
#define SHUT_RDWR 2
#define RTLD_NOW 2
extern const struct in6_addr in6addr_any;
int socket(int, int, int); int bind(int, const struct sockaddr *, socklen_t); int listen(int, int);
int accept(int, struct sockaddr *, socklen_t *); int connect(int, const struct sockaddr *, socklen_t);
ssize_t send(int, const void *, size_t, int); ssize_t recv(int, void *, size_t, int);
ssize_t sendto(int, const void *, size_t, int, const struct sockaddr *, socklen_t);
ssize_t recvfrom(int, void *, size_t, int, struct sockaddr *, socklen_t *);
int setsockopt(int, int, int, const void *, socklen_t); int getsockopt(int, int, int, void *, socklen_t *);
int getsockname(int, struct sockaddr *, socklen_t *); int getpeername(int, struct sockaddr *, socklen_t *);
int shutdown(int, int); int ioctl(int, unsigned long, ...);
int getaddrinfo(const char *, const char *, const struct addrinfo *, struct addrinfo **); void freeaddrinfo(struct addrinfo *);
int getnameinfo(const struct sockaddr *, socklen_t, char *, socklen_t, char *, socklen_t, int); const char *gai_strerror(int);
int getifaddrs(struct ifaddrs **); void freeifaddrs(struct ifaddrs *);
const char *inet_ntop(int, const void *, char *, socklen_t); int inet_pton(int, const char *, void *);
in_addr_t inet_addr(const char *); char *inet_ntoa(struct in_addr);
uint16_t htons(uint16_t); uint16_t ntohs(uint16_t); uint32_t htonl(uint32_t); uint32_t ntohl(uint32_t);
int uname(struct utsname *);
void *dlopen(const char *, int); void *dlsym(void *, const char *); int dlclose(void *); char *dlerror(void);
#ifdef __cplusplus
}
#endif
#endif
