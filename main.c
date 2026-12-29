/*

File: main.c

Description: Server software initializes here.

*/

#include "compability_layer.h"
#include "protocol.h"
#include "server.h"
#include "console.h"

Client clients[MC_MAXPLAYERS] = {0};
Server server = {0};

volatile sig_atomic_t running = 1;

void close_signal(int sig)
{    
    running = 0;
}

int main(void)
{
    // Add a handler for CTRL+C signal for closing server...
    setsignalhandler(&close_signal);

    // Read server properties, it will use default values if config is invalid.
    readServerConfig(&server);

    if(net_init() != 0)
    {
        net_error("Startup failed.");
        net_cleanup();
        return -1;
    }
    
    memset(clients, INVALID_SOCKET, sizeof clients);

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

        struct timeval timeoutMs = { 0, 10000 };
        if(select(maxfd + 1, &readSet, NULL, NULL, &timeoutMs) == SOCKET_ERROR)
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
                    uint8_t disconnect[65];
                    disconnect[0] = 0x0e;
                    write_string(disconnect + 1, "Server is full!");
                    tcp_send(s, disconnect, sizeof disconnect);
                    net_close(s);
                }
                else 
                {
                    clients[id].socket = s;
                    clients[id].netInfo = incomingData; 
                    clients[id].used = 0;
                    clients[id].state = STATUS_CONNECTING;
                    ++server.playerCount;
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
                --server.playerCount;
                continue;
            }

            if(n == SOCKET_ERROR)
            {
                drop_client(i);
                --server.playerCount;
                continue;
            }

            if(onPacketReceived(i, (uint8_t*)data, n) != 0) {
                drop_client(i);
                --server.playerCount;
            }
        }
    }

    /* Server Closed */

    infMessage("Shutting down server...");

    for (int i = 0; i < MC_MAXPLAYERS; ++i) {
        if (clients[i].socket != INVALID_SOCKET) {
            sendPacket(i, S2C_DISCONNECT, "Server closed!");
            net_close(clients[i].socket);
        }
    }

    net_close(listenSc);
    net_cleanup();    

    return 0;
}