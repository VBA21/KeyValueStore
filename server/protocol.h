#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "kv_limits.h"
#include <stddef.h>

enum session_state{ST_NORMAL, ST_IN_TRANSACTION, ST_CLOSED};

typedef struct session{
    int fd;
    enum session_state state;
    unsigned id;
}session;

void protocol_handle(const char* crt_line, session* crt_session, char* buf, size_t buf_size);


#endif