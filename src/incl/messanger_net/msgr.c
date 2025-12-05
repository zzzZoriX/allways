#include "msgr.h"

const text get_my_ip(void){
    static char ip[INET_ADDRSTRLEN];
    char hostname[256];
    struct addrinfo hints = {0}, *results;

    if(gethostname(hostname, sizeof(hostname)) == SOCKET_ERROR)
        return NULL;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if(getaddrinfo(hostname, NULL, &hints, &results) != 0)
        return NULL;

    if(!results)
        return NULL;

    struct sockaddr_in* addr_v4 = (struct sockaddr_in*)results[0].ai_addr;
    inet_ntop(AF_INET, &addr_v4->sin_addr, ip, sizeof(ip));

    freeaddrinfo(results);
    return ip;
}

// server/client

int ALWSDDECL accept_connection(SOCKET* peer_sock, SOCKET user_listen_sock){
    printf("[INFO]: IP:port : %s:%d\nWaiting for incoming connections...\n", get_my_ip(), PORT);

    while(true){
        *peer_sock = accept(user_listen_sock, NULL, NULL);
        if(*peer_sock == INVALID_SOCKET)
            continue;

        printf("[INFO]: Someone connected!\n");
        break;
    }

    return ALWSSUCC;
}

int ALWSDDECL connect_to(SOCKET* user_conn_sock, const text ip){
    *user_conn_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if(*user_conn_sock == INVALID_SOCKET)
        return ALWSECCSOCKET;

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    if(inet_pton(AF_INET, ip, &addr.sin_addr.S_un.S_addr) != 1){
        printf("[ERROR]: Invalid IP address!\n");

        closesocket(*user_conn_sock);

        return ALWSEINVALIP;
    }

    if(connect(*user_conn_sock, (struct sockaddr*)&addr, sizeof(addr)) != 0){
        printf("[ERROR]: Can't connect to the IP! Error code: %d\n", WSAGetLastError());
        
        closesocket(*user_conn_sock);

        return ALWSECANTCONN;
    }

    printf("[INFO]: You have connected to %s!\n", ip);
    
    return ALWSSUCC;
}

// inits

int ALWSFDECL init_listen_sock(SOCKET* listen_sock, const text ip){
    *listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if(*listen_sock == INVALID_SOCKET){
        printf("[ERROR]: Can't create your listen socket! Error code: %d", WSAGetLastError());

        return WSAGetLastError();
    }

    int reuse = 1;
    if(setsockopt(*listen_sock, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(reuse)) == SOCKET_ERROR){
        printf("[WARNING]: Set socket options failed with error: %d\n", WSAGetLastError());
    }

    struct sockaddr_in addr;
    
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);

    if(inet_pton(AF_INET, ip, &addr.sin_addr.S_un.S_addr) != 1){
        
        addr.sin_addr.S_un.S_addr = INADDR_ANY;
        printf("[INFO]: Using INADDR_ANY (0.0.0.0)\n");
    }

    if(bind(*listen_sock, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR){
        printf("[ERROR]: Can't bind your socket with your IP! Error code: %d\n", WSAGetLastError());

        addr.sin_addr.s_addr = INADDR_ANY;
        printf("[INFO]: Retrying with INADDR_ANY...\n");
        
        if(bind(*listen_sock, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR){
            printf("[ERROR]: Bind failed even with INADDR_ANY! Error: %d\n", WSAGetLastError());
            
            closesocket(*listen_sock);
            
            return ALWSECANTBIND;
        }
    }

    if(listen(*listen_sock, SOMAXCONN) == SOCKET_ERROR){
        printf("[ERROR]: Can't start listening your socket! Error code: %d", WSAGetLastError());

        closesocket(*listen_sock);

        return ALWSECANTLISTN;
    }

    return ALWSSUCC;
}

int ALWSFDECL init_peer_sock(SOCKET* peer_sock){
    *peer_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if(*peer_sock == INVALID_SOCKET){
        printf("[ERROR]: Can't create your peer socket! Error code: %d", WSAGetLastError());

        return WSAGetLastError();
    }
    
    return ALWSSUCC;
}

// io


int ALWSDDECL send_to(SOCKET peer_sock, message* msg){
    text buffer;
    size buffer_size;

    int result = pack_message(msg, &buffer, &buffer_size);
    if(result != ALWSSUCC){
        printf("[ERROR]: Can't pack your message! Error code: %d\n", result);

        return result;
    }

    size net_buffer_size = htonl(buffer_size);
    result = send(peer_sock, (text)&net_buffer_size, sizeof(net_buffer_size), 0);
    if(result == SOCKET_ERROR){
        printf("[ERROR]: Error occurred while sending a message! Error code: %d\n", WSAGetLastError());

        return ALWSESENDMSG;
    }

    size total_sent = 0;
    int sent = 0;

    while(total_sent < buffer_size){
        sent = send(peer_sock, buffer + total_sent, buffer_size - total_sent, 0);
        if(sent == SOCKET_ERROR){
            printf("[ERROR]: Error sending message! Error: %d\n", WSAGetLastError());

            free(buffer);
            
            return ALWSESENDMSG;
        }

        total_sent += sent;
    }
    
    return ALWSSUCC;
}

int ALWSDDECL read_from(SOCKET peer_sock, message* msg){
    size net_buffer_size;
    int rbytes = 0;
    int total_read = 0;

    while(total_read < sizeof(net_buffer_size)){
        rbytes = recv(peer_sock, (char*)&net_buffer_size + total_read, 
                     sizeof(net_buffer_size) - total_read, 0);
        if(rbytes <= 0){
            if(rbytes == 0)
                printf("[INFO]: Connection closed by peer.\n");
            else
                printf("[ERROR]: Error reading message size! Error: %d\n", WSAGetLastError());
            
            return ALWSEREADMSG;
        }
        
        total_read += rbytes;
    }

    size buffer_size = ntohl(net_buffer_size);

    if(buffer_size == 0 || buffer_size > ALWSMAXMSGSIZE){
        printf("[WARNING]: Invalid message size: %llu\n", buffer_size);
        
        return ALWSEREADMSG;
    }

    text buffer = (text)malloc(sizeof(char) * buffer_size);
    if(!buffer)
        return ALWSEMALLOC;

    total_read = 0;

    while(total_read < buffer_size){
        rbytes = recv(peer_sock, buffer + total_read, buffer_size - total_read, 0);
        if(rbytes <= 0){
            printf("[ERROR]: Error reading message data! Error: %d\n", WSAGetLastError());
            
            free(buffer);
            
            return ALWSEREADMSG;
        }

        total_read += rbytes;
    }

    int result = unpack_message(msg, buffer, buffer_size);
    free(buffer);

    if(result != ALWSSUCC){
        printf("[ERROR]: Can't unpack recieved message! Error code: %d\n", result);

        free_message(msg);

        return result;
    }
    
    return ALWSSUCC;
}

DWORD ALWSCDECL in_handler(LPVOID arg){
    user_ll_data* ulld = (user_ll_data*)arg;
    message recmsg; 

    while(true){
        int rres = read_from(ulld->peer_socket, &recmsg);
        if(rres != ALWSSUCC)
            return rres;

        printf("%s: %s\n", recmsg.from->user_name, recmsg.data);

        free_message(&recmsg);
    }

    return ALWSSUCC;
}

DWORD ALWSCDECL out_handler(LPVOID arg){
    user_ll_data* ulld = (user_ll_data*)arg;
    message usermsg;

    while(true){
        char msgbuffer[ALWSMAXMSGSIZE];

        if(fgets(msgbuffer, sizeof(msgbuffer), stdin) == NULL){
            printf("[ERROR]: Failed to read input!\n");
            
            return ALWSESENDMSG;
        }

        size_t len = strlen(msgbuffer);
        if(len > 0 && msgbuffer[len-1] == '\n'){
            msgbuffer[len-1] = '\0';
        }
        
        if(strlen(msgbuffer) == 0){
            printf("[INFO]: Empty message ignored\n");

            continue;
        }

        int mmres = make_message(&usermsg, ulld->user, msgbuffer);
        if(mmres != ALWSSUCC){
            printf("[ERROR]: Failed to create a message!\n");

            return mmres;
        }

        int sres = send_to(ulld->peer_socket, &usermsg);
        if(sres != ALWSSUCC)
            return sres;

        free_message(&usermsg);
    }

    return ALWSSUCC;
}