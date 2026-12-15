#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>

#include "netio.h"
#include "tcpsock.h"
#include "kv_limits.h"

int main(int argc, char *argv[])
{
    if (argc != 3 && argc!=2) {
        fprintf(stderr, "To use: %s <ip> [port]. The ip address is mandatory, the port is optional. Default port is: %d \n", argv[0], DEFAULT_PORT);
        return EXIT_FAILURE;
    }
    uint16_t crt_port=DEFAULT_PORT;
    if(argc==3)
    {
        crt_port=(uint16_t)atoi(argv[2]);
    }
    int sd = tcp_connect(argv[1],crt_port);
    if (sd == -1)
        return EXIT_FAILURE;

    char buf[MAX_LINE];
    for (;;) {
        fd_set rd;
        FD_ZERO(&rd);
        FD_SET(STDIN_FILENO, &rd);
        FD_SET(sd, &rd);

        /* Așteptăm simultan două surse; un read() blocant pe una ar ignora-o
         * pe cealaltă. */
        if (select(sd + 1, &rd, NULL, NULL, NULL) == -1) {
            perror("select");
            break;
        }
        if (FD_ISSET(sd, &rd)) {        /* date de la server */
            ssize_t n = read(sd, buf, sizeof buf);
            if (n <= 0) {
                fprintf(stderr, "Conexion closed by server\n");
                break;
            }
            fwrite(buf, 1, (size_t)n, stdout);
            fflush(stdout);
        }
        if (FD_ISSET(STDIN_FILENO, &rd)) {      /* linie de la tastatură */
            if (fgets(buf, sizeof buf, stdin) == NULL)
                break;                  /* Ctrl+D */
            if (writen(sd, buf, strlen(buf)) == -1)
                break;
        }
    }
    close(sd);
    return EXIT_SUCCESS;
}
