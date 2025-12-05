#include "./incl/messanger_net/msgr.h"
#include "incl/alwsdefs.h"
#include <winbase.h>
#include <winnt.h>
#include <winsock2.h>

int ALWSCDECL main(int c, char* a[]){
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    
    char client_ip[20];
    SOCKET  user_listen_sock = INVALID_SOCKET,
            peer_sock = INVALID_SOCKET;
    user    user_data;
    int     choice;

    printf("Choose autorize method:\n1: registration\n2: autorization\n3: Exit\n\nYour choice: ");
    scanf("%d", &choice);
    getchar();
    printf("\n");

    switch(choice){
        case 1:
            char name[31];
            
            printf("Write your name (30 symbols limit): ");
            scanf("%30s", name);

            /*
                TODO:
                    add some impact for ID
            */
            int rres = registration(&user_data, name, 12);
            if(rres != ALWSSUCC){
                printf("[ERROR]: Can't register your account... Error number %d\n", rres);

                WSACleanup();
                return rres;
            }

            printf("[INFO]: You have registered as %s!\n\n", user_data.user_name);
            break;

        case 2:
            char path[100];

            printf("Enter a path of your user_data file: ");
            scanf("%99s", path);

            int ares = autorization(&user_data, path);
            if(ares != ALWSSUCC){
                printf("[ERROR]: Can't autorize your account... Error number %d\n", ares);

                WSACleanup();
                return ares;
            }

            printf("[INFO]: You have autorized as %s!\n\n", user_data.user_name);
            break;

        case 3:
            WSACleanup();

            return ALWSSUCC;

        default:
            printf("Wrong choise!");

            free_user(&user_data);

            WSACleanup();
            return ALWSEWCHOISE;
    }


    printf("Choose mode:\n1: Wait for connections\n2: Connect\n3: Exit\n\nYour choise: ");
    scanf("%d", &choice);
    getchar();
    printf("\n");

    switch(choice) {
        case 1:
            int ilsres = init_listen_sock(&user_listen_sock, get_my_ip());
            if(ilsres != ALWSSUCC){
                free_user(&user_data);

                WSACleanup();
                return ilsres;
            }

            accept_connection(&peer_sock, user_listen_sock);

            break;

        case 2:
            printf("Enter the IP to which we will connect: ");
            scanf("%19s", client_ip);
            
            while(getchar() != '\n'); // cleanup the buffer

            int ipsres = init_peer_sock(&peer_sock);
            if(ipsres != ALWSSUCC){
                free_user(&user_data);

                WSACleanup();

                return ipsres;
            }

            int result = connect_to(&peer_sock, client_ip);
            if(result != ALWSSUCC){
                free_user(&user_data);

                WSACleanup();
                return result;
            }

            break;

        case 3:
            free_user(&user_data);

            WSACleanup();

            return ALWSSUCC;

        default:
            printf("Wrong choise!");

            free_user(&user_data);

            WSACleanup();
            return ALWSEWCHOISE;
    }

    user_ll_data ulld = {0}; // for handlers

    ulld.peer_socket = peer_sock;
    ulld.user = &user_data;

    HANDLE in_thread = CreateThread(
        NULL,
        0,
        in_handler,
        (LPVOID)&ulld,
        0,
        NULL
    );
    HANDLE out_thread = CreateThread(
        NULL, 
        0,
        out_handler,
        (LPVOID)&ulld,
        0,
        NULL
    );

    if(!in_thread || !out_thread){
        printf("[ERROR]: Failed to create an i/o threads!\n");

        closesocket(user_listen_sock);
        closesocket(peer_sock);

        free_user(&user_data);

        WSACleanup();
        return ALWSECANTCTHRD;
    }

    WaitForSingleObject(in_thread, INFINITE);
    WaitForSingleObject(out_thread, INFINITE);

    CloseHandle(in_thread);
    CloseHandle(out_thread);


    free_user(&user_data);
    closesocket(peer_sock);
    closesocket(user_listen_sock);

    WSACleanup();
    return ALWSSUCC;
}