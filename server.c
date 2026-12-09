#include "net_wrapper.h"
#include "protocol.h"
#include "server.h"

Client clients[MC_MAXPLAYERS];

void sendPacket(int id, int packetType)
{
    Client* c = &clients[id];

    switch(packetType)
    {
        case S2C_IDENTIFY:
        {
            uint8_t identify[131];
            identify[0] = 0x00;
            identify[1] = 0x07;
            write_string(identify + 2,  serverName);
            write_string(identify + 66, serverMotd);
            identify[130] = 0;        
            tcp_send(c->socket, identify, sizeof identify);            
            break;
        }
        case S2C_DISCONNECT:
        {
            uint8_t disconnect[65];
            disconnect[0] = 0x0e;
            write_string(disconnect + 1, "Invalid Minecraft version!\0");
            break;
        }
    }

}

int handlePacket(int id, uint8_t* packet, size_t size)
{
/*
    This function is called when packet has been fully sent. Packet sizes are pre-defined in Minecraft Protocol 7
    Client buffer is the array of packets client has sent to server, we know when packet ends because sizes are pre defined
    So that means if there are more packets in the buffer than packet size we know one packet is fully sent
    We check first element in packet buffer for instance it is 0x02 which is packet header for Minecraft level initilization
    Which also tells us the predefined packet size which is 1 byte
    We handle the packet, we remove packet header+content and shift the leftover packets to first element
    Because we knew when packet ended we also know that the byte that comes after that is also a packet header
    Which is now in the first element of the buffer array, for instance we see the new packet header tells us
    This packet is player identification which is 131 bytes in total
    So, we wait until we get 131 bytes, if there are 131 or more that means packet is fully sent, we work with first 131 bytes
    We handle the packet, we remove the 131 bytes and shift the array elements back to first element [0] which again tells us
    What packet it is and it's size.
*/
    Client* c = &clients[id];

    switch(packet[0])
    {
        case C2S_IDENTIFY:
        {
            int protocolVersion = *(packet + 1);
            uint8_t* username = (packet + 2);
            net_cstring(username, (65 - 2));
            int usertype = *(packet + 130);

            strncpy((char*)c->username, (char*)username, 16);

            if(protocolVersion != 7)
            {
                sendPacket(id, S2C_DISCONNECT);
                return -1;
            }

            printf("A player has connected to the server, username: %s, usertype: %d protocol version: %d\n", c->username, usertype, protocolVersion);


            sendPacket(id, S2C_IDENTIFY);            
            break;
        }
        default:
        {
            return -1;
        }

    }

    memmove(c->buff, c->buff + size , c->used - size);
    c->used -= size;

    return 0;
}

int onPacketReceived(int id, uint8_t* packet, size_t size)
{
    Client* c = &clients[id];

    // Invalid packet. Either client tried to send malicious packet to cause buffer overflow or server failed to perceive packets.
    if(c->used + size > MC_MAXPACKET)
    {
        return -1;
    }

    memcpy(c->buff + c->used, packet, size);
    c->used+= size;

    while(c->used >= 1)
    {
        if(isValidPacket(c->buff[0]))
        {
            int len = getPacketSize(c->buff[0]);

            if(c->used>=len) // If packet fully received.
            {
                handlePacket(id,  c->buff, len);
            }
            else // Wait until packet is fully received.
            {
                break;
            }
        }
        else return -1;
    }
    return 0;
}   

void drop_client(int i)
{
    net_close(clients[i].socket);
    clients[i].used = 0;
    clients[i].socket = INVALID_SOCKET;    
}

int main(void)
{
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
    me.sin_port = htons(port);
    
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

    printf("Minecraft c0.30 server has been initialized in %d/tcp port.\n", ntohs(me.sin_port));

    while(1)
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