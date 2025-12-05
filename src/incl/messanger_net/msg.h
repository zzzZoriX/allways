#ifndef MSGR_H
#define MSGR_H

#include <stdlib.h>
#include <string.h>
#include <winsock2.h>

#include "user.h"
#include "../alwsdefs.h"

typedef struct
msg {
    text    data;
    size    msg_length;
    user*   from;
} message;


int ALWSFDECL   make_message(
    message*    msg,
    user*       from,
    text        data
);

void ALWSDDECL  free_message(
    message*    msg
);

int ALWSFDECL pack_message(
    const message* msg,
    text*       buffer,
    size*       buffer_size
);

int ALWSFDECL unpack_message(
    message*    msg,
    const text  buffer,
    size        buffer_size
);

size ALWSFDECL calculate_msg_size(
    const message*  msg
);

#define EMPTY_MESSAGE {"", 0, NULL, NULL}

#endif // MSGR_H