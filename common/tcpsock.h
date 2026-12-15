/* tcpsock.h - crearea socket-urilor TCP de ascultare și de client
 * Reunește secvențele socket/bind/listen și socket/connect prezentate în
 * Laboratorul 5. */
#ifndef TCPSOCK_H
#define TCPSOCK_H

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* Socket de ascultare pe toate interfețele, la portul dat. Întoarce
 * descriptorul sau -1. */
static inline int tcp_listen(uint16_t port, int backlog)
{
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd == -1) {
        perror("socket");
        return -1;
    }

    /* permite repornirea imediată a serverului (Laboratorul 6) */
    int on = 1;
    setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(sd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("bind");
        close(sd);
        return -1;
    }
    if (listen(sd, backlog) == -1) {
        perror("listen");
        close(sd);
        return -1;
    }
    return sd;
}

/* Conectare la serverul cu adresa IPv4 (text) și portul date. Întoarce
 * descriptorul sau -1. */
static inline int tcp_connect(const char *ip, uint16_t port)
{
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        fprintf(stderr, "adresa IPv4 invalida: %s\n", ip);
        return -1;
    }

    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd == -1) {
        perror("socket");
        return -1;
    }
    if (connect(sd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("connect");
        close(sd);
        return -1;
    }
    return sd;
}

/* Adresa unui capăt, în forma "a.b.c.d:port". */
static inline const char *addr_str(const struct sockaddr_in *a,
                                   char *buf, size_t len)
{
    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &a->sin_addr, ip, sizeof ip);
    snprintf(buf, len, "%s:%u", ip, (unsigned)ntohs(a->sin_port));
    return buf;
}

#endif
