#ifndef CLIENTP_H
#define CLIENTP_H

#include <winsock2.h>
#include <WS2tcpip.h>
#include <stdio.h>
#include <stdbool.h>

#include "msg.h"
#include "user.h"
#include "../alwsdefs.h"

#define PORT 12322

const text get_my_ip(void);

typedef struct  {
    SOCKET peer_socket;
    user* user;
} user_ll_data;

// server
int ALWSFDECL init_listen_sock(
    SOCKET*     listen_sock,
    const text  ip
);

int ALWSDDECL accept_connection(
    SOCKET*     peer_sock,
    SOCKET      user_listen_sock
);

// client
int ALWSFDECL init_peer_sock(
    SOCKET*     peer_sock
);

int ALWSDDECL connect_to(
    SOCKET*     user_conn_sock,
    const text  ip
);

// io
int ALWSDDECL send_to(
    SOCKET      peer_sock,
    message*    msg
);

int ALWSDDECL read_from(
    SOCKET      peer_sock,
    message*    msg
);

DWORD ALWSCDECL in_handler(
    LPVOID arg
);

DWORD ALWSCDECL out_handler(
    LPVOID arg
);

#endif // CLIENTP_H