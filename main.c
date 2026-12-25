/*

File: main.c

Description: Server software initializes here.

*/

#include "net_wrapper.h"
#include "protocol.h"
#include "server.h"
#include "console.h"

Client clients[MC_MAXPLAYERS] = {0};
Server server = {0};

int running = 1;

void close_signal(int sig)
{
    infMessage("Shutting down server...");
    running = 0;
}

int main(void)
{
#ifdef _WIN32
    signal(SIGINT, close_signal);
    signal(SIGTERM, close_signal);
#else
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);

    sa.sa_handler = close_signal;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
#endif
    
    
    readServerConfig(&server);

    if(net_init() != 0)
    {
        net_error("Startup failed.");
        net_cleanup();
        return -1;
    }

    for(int i = 0; i < MC_MAXPLAYERS; ++i)
        memset(&clients[i], INVALID_SOCKET, sizeof(clients[i]));

    socket_t listenSc = socket(AF_INET, SOCK_STREAM, 0);

    if(listenSc == INVALID_SOCKET)
    {
        net_error("socket");
        net_cleanup();
        return -1;
    }

    struct sockaddr_in me;
    memset(&me, 0, sizeof me);
    me.sin_family = AF_INET;
    me.sin_addr.s_addr = htonl(INADDR_ANY);
    me.sin_port = htons(server.port);
    
    if(bind(listenSc, (struct sockaddr*)&me, sizeof me) == SOCKET_ERROR)
    {
        net_error("bind");
        net_close(listenSc);
        net_cleanup();
        return -1;
    }

    if(listen(listenSc, SOMAXCONN) == SOCKET_ERROR)
    {
        net_error("listen");
        net_close(listenSc);
        net_cleanup();
        return -1;
    }    

    infMessage("Minecraft c0.30 server has been initialized in %d/tcp port.", ntohs(me.sin_port));

    while(running)
    {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(listenSc, &readSet);
        int maxfd = listenSc;

        for(int i = 0; i < MC_MAXPLAYERS; ++i)
        {
            if(clients[i].socket == INVALID_SOCKET) continue;

            FD_SET(clients[i].socket, &readSet);
            if(clients[i].socket > maxfd)
                maxfd = clients[i].socket;
        }

        if(select(maxfd + 1, &readSet, NULL, NULL, NULL) == SOCKET_ERROR)
        {
            net_error("select");
            net_cleanup();
            return -1;
        }

        if(FD_ISSET(listenSc, &readSet))
        {
            struct sockaddr_in incomingData;
            memset(&incomingData, 0, sizeof incomingData);
            unsigned int dataLen = sizeof incomingData;

            socket_t s = accept(listenSc, (struct sockaddr*)&incomingData, &dataLen);
            if(s != INVALID_SOCKET)
            {
                int id = -1;

                for(int i = 0; i < MC_MAXPLAYERS; ++i)
                {
                    if(clients[i].socket == INVALID_SOCKET)
                    {
                        id = i;
                        break;
                    }
                }

                if(id == -1) // Server is full.
                {
                    // TO:DO Send server is full info.
                    net_close(s);
                }
                else 
                {
                    clients[id].socket = s;
                    clients[id].netInfo = incomingData; 
                    clients[id].used = 0;
                }
            }
        }

        for(int i = 0; i < MC_MAXPLAYERS; ++i)
        {
            if(clients[i].socket == INVALID_SOCKET || !FD_ISSET(clients[i].socket, &readSet))
                continue;

            /* TO:DO send and receive data here. */
            uint8_t data[1024 + 131];
            int n = recv(clients[i].socket, (uint8_t*)&data, sizeof data, 0);

            if(n == 0) // Socket closed.
            {
                drop_client(i);
                continue;
            }

            if(n == SOCKET_ERROR)
            {
                drop_client(i);
                continue;
            }

            if(onPacketReceived(i, (uint8_t*)data, n) != 0) {
                drop_client(i);
            }
        }
    }

    return 0;
}