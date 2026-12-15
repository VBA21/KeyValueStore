#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include "netio.h"
#include "tcpsock.h"
#include "kv_limits.h"
#include "protocol.h"


/* Date partajate de toate firele: accesul se protejează cu un mutex. */
static long served;
static pthread_mutex_t served_lock = PTHREAD_MUTEX_INITIALIZER;

struct conn {                           /* argumentul transmis fiecărui fir */
    int fd;
    struct sockaddr_in from;
};

static void *treat(void *arg)
{
    struct conn *c = arg;
    char who[32], line[MAX_LINE], reply[MAX_REPLY];
    addr_str(&c->from, who, sizeof who);
    pthread_mutex_lock(&served_lock);       /* ---- secțiune critică ---- */
    long nr = ++served;
    pthread_mutex_unlock(&served_lock);     /* ---- cât mai scurtă ---- */
    session treat_session={c->fd,ST_NORMAL,nr};
    while (read_line(c->fd, line, sizeof line) >= 0) {
        printf("[SERVER] request client %ld from %s\n",nr,who);
        protocol_handle(line,&treat_session,reply,sizeof(reply));
        if (writen(c->fd, reply, strlen(reply)) == -1)
            break;
        if(treat_session.state==ST_CLOSED)
        {
            break;
        }
    }
    printf("[server] deconectat: %s\n", who);

    /* firul este responsabil de resursele primite */
    close(c->fd);
    free(c);
    return NULL;
}

int main(int argc, char* argv[])
{
    /* un client dispărut nu trebuie să oprească întregul proces */
    signal(SIGPIPE, SIG_IGN);
    int PORT = DEFAULT_PORT;
    if(argc>1)
    {
        if(atoi(argv[1])<1024 || atoi(argv[1])>65535)
        {
            fprintf(stderr, "invalid port\n");
            return EXIT_FAILURE;
        }
        PORT=atoi(argv[1]);
    }
    int sd = tcp_listen(PORT, BACKLOG);
    if (sd == -1)
        return EXIT_FAILURE;
    printf("[server] astept la portul %d\n", PORT);

    for (;;) {
        /* Fiecare fir primește propria structură, alocată dinamic. Transmiterea
         * adresei unei variabile locale (&client) ar fi o eroare: bucla o
         * suprascrie la următorul accept(), posibil înainte ca firul să o fi
         * citit. */
        struct conn *c = malloc(sizeof *c);
        if (c == NULL) {
            perror("malloc");
            continue;
        }
        socklen_t len = sizeof c->from;
        c->fd = accept(sd, (struct sockaddr *)&c->from, &len);
        if (c->fd == -1) {
            perror("accept");
            free(c);
            continue;
        }

        pthread_t tid;
        int err = pthread_create(&tid, NULL, treat, c);
        /* funcțiile pthread întorc codul de eroare, nu setează errno */
        if (err != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            close(c->fd);
            free(c);
            continue;
        }
        /* Fir detașat: resursele sale se eliberează automat la terminare, fără
         * pthread_join() - echivalentul evitării proceselor zombie. */
        pthread_detach(tid);
    }
}
