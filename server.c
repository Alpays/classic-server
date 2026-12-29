/*

File: server.c

Description: Methods for TCP Server and some other server stuff such as world/properties files.

*/

#include "compability_layer.h"
#include "protocol.h"
#include "server.h"
#include "console.h"

void sendPacket(int id, int packetType, ...)
{
    Client* c = &clients[id];

    switch(packetType)
    {
        case S2C_IDENTIFY:
        {
            uint8_t identify[131];
            identify[0] = 0x00;
            identify[1] = 0x07;
            write_string(identify + 2,  server.name);
            write_string(identify + 66, server.motd);
            identify[130] = 0;        
            tcp_send(c->socket, identify, sizeof identify);            
            break;
        }
        case S2C_DISCONNECT:
        {
            va_list args;
            va_start(args, packetType);
            uint8_t disconnect[65];
            disconnect[0] = 0x0e;
            const char* str = va_arg(args, const char*);
            write_string(disconnect + 1, str);
            tcp_send(c->socket, disconnect, sizeof disconnect);
            va_end(args);

            drop_client(id);
            break;
        }
        case S2C_LEVEL_INIT:
        {
            tcp_send(c->socket, (uint8_t*)0x02, 1);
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

    int r = 0; // Return value
    if(c->state == STATUS_CONNECTING)
    {
        switch(packet[0])
        {
            case C2S_IDENTIFY:
            {
                int protocolVersion = *(packet + 1);
                uint8_t* username = (packet + 2);
                net_cstring(username, (65 - 2));
                int usertype = *(packet + 130);

                strncpy((char*)c->username, (char*)username, 16);
                c->username[16] = '\0';
    
                for(int i = 0; i < MC_MAXPLAYERS; ++i)
                {
                    if(i != id && clients[i].socket != INVALID_SOCKET)
                    {
                        char client_username[17]; 
                        strcpy(client_username, (char*)c->username);
                        strlwr(client_username);
                        char target_username[17];
                        strcpy(target_username, (char*)clients[i].username);
                        strlwr(target_username);
                        if(strcmp(client_username, target_username) == 0)
                        {
                            //infMessage("Kicking user with name: %s ip: %s reason: username already in use!", clients[id].username, clients[id].netInfo.sin_addr.s_addr);
                            sendPacket(id, S2C_DISCONNECT, "Username in use!");
                            r = -1;
                        }
                    }
                }   
                

                infMessage("A player has connected to the server, username: %s, usertype: %d protocol version: %d\n", c->username, usertype, protocolVersion);

                sendPacket(id, S2C_IDENTIFY);
                c->state = STATUS_CONNCONFIRMED;
                if(protocolVersion != 7)
                {
                    sendPacket(id, S2C_DISCONNECT, "Invalid version!");  
                    r = -1;
                }
                break;
            }
            default:
            {
                r = -1;
            }
        }
    }
    else if(c->state == STATUS_CONNCONFIRMED) // In this state, player established connnection and now we have to send them world data.
    // Player will not send any packet to server inn this state.
    {
        sendPacket(id, S2C_LEVEL_INIT);
    }

    memmove(c->buff, c->buff + size , c->used - size);
    c->used -= size;

    return r;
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

    int r = 0;

    while(c->used >= 1)
    {
        if(isValidPacket(c->buff[0]))
        {
            int len = getPacketSize(c->buff[0]);

            if(c->used>=len) // If packet fully received.
            {
                r = handlePacket(id, c->buff, len);
            }
            else // Wait until packet is fully received.
            {
                break;
            }
        }
        else return -1;
    }
    return r;
}   

void drop_client(int i)
{
    infMessage("%s (%d) has been dropped.", clients[i].username, i);
    net_close(clients[i].socket);
    clients[i].used = 0;
    clients[i].socket = INVALID_SOCKET;
}


void readServerConfig(Server* s)
{
    // Set server values to defaults beforehand in case server.properties can not be read.
    // If valid information can be read from server.properties it gets replaced in this function.
    strcpy(s->name, def_serverName);
    strcpy(s->motd, def_serverMotd);
    s->port = def_port;       

    infMessage("Reading config from server.properties...");

    FILE* f;
    f = fopen("server.properties", "r");

    if(f == NULL)
    {
        // If server.properties does not exist.
        infMessage("server.properties does not exist, creating one.");
        f = fopen("server.properties", "ar");
        fprintf(f, "#Minecraft server properties\n");

        time_t now = time(NULL);
        char* local_date = ctime(&now);
        fprintf(f, "#%s", local_date);

        fprintf(f, "name = %s\n", def_serverName);
        fprintf(f, "motd = %s\n", def_serverMotd);
        fprintf(f, "port = %d\n", def_port);     
    }
    else
    {
        // Maximum a line in server.properties can be is 71 characters, server name/motd limit is 64 which has 7 character header
        char buff[7 + 64]; 
        for(int line = 1; line <= 5; ++line)
        {
            char* result = fgets(buff, sizeof(buff), f);
            if(result != NULL)
            {
                switch(line) // Which line we are reading on server.properties right now.
                {
                    case 3: // read server name
                    {
                        if(strncmp(result, "name = ", 7) == 0)
                        {
                            size_t nameLength = strlen(result) - 7; // Length of server name minus header and \n at the end.
                            if(nameLength > 64) nameLength = 64;
                            if(nameLength < 3)
                            {
                                warnMessage("Failed to read server name from server.properties (Name too short) using default.");
                                continue;
                            } 
                            memset(s->name, '\0', sizeof s->name);
                            strncpy(s->name, result + 7, nameLength - 1);
                            infMessage("Server name successfully read from config = %s", s->name);
                        }
                        else warnMessage("Failed to read server name from server.properties (Bad config) using default.");
                        break;
                    }
                    case 4: // read server motd
                    {
                        if(strncmp(result, "motd = ", 7) == 0)
                        {
                            size_t motdLength = strlen(result) - 7; // Length of server motd minus header and \n at the end.
                            if(motdLength > 64) motdLength = 64;
                            if(motdLength < 3)
                            {
                                warnMessage("Failed to read server motd from server.properties (Name too short) using default.");
                                continue;
                            }
                            memset(s->motd, '\0', sizeof s->motd);
                            strncpy(s->motd, result + 7, motdLength - 1);

                            infMessage("Server motd successfully read from config = %s", s->motd);
                        }
                        else warnMessage("Failed to read server motd from server.properties (Bad config) using default.");
                        break;
                    } 
                    case 5: // TO:DO read server port
                    {
                        if(strncmp(result, "port = ", 7) == 0)
                        {
                            size_t portLength = strlen(result) - 7; // Length of server port minus header and \n in the end.
                            if(portLength > 5) portLength = 5;
                            // Read port from file.
                            char port_value[6];    
                            
                            strncpy(port_value, result + 7, portLength);

                            // Check if port is valid.
                            uint8_t isValidPort = 1;
                            for(int i = 0; i < portLength - 1; ++i)
                            {
                                if(!isdigit(port_value[i]))
                                {
                                    isValidPort = 0;
                                    break;
                                }
                            }

                            int port = atoi(port_value);

                            if(port < 0 || port > 65535)
                            {
                                isValidPort = 0;
                            }

                            // Use the port from config if it's valid.

                            if(isValidPort)
                            {
                                s->port = port;
                                infMessage("Server port successfully read from config = %d", s->port);
                            }
                            else
                            {
                                warnMessage("Failed to read server port from server.properties (Invalid port value) using default.");
                            }
                        
                        }
                        else warnMessage("Failed to read server port from server.properties (Bad config) using default.");
                        break;
                    }
                }
            }

        }

    }
    fclose(f);
};

void write_string(uint8_t* packet, const char* string)
{
    for(int i = 0; i < strlen(string); ++i)
    {
        packet[i] = string[i];
    }
}


int tcp_send(socket_t socket, uint8_t* packet, size_t size)
{
    int sent = 0;

    while(sent < size)
    {
        int n = send(socket, packet + sent, size - sent,0);
        if(n < 1) return n;
        sent+=n;
    }
    return 0;
}

char* strlwr(char* s)
{
    if (!s) return 0;
    for (unsigned char *p = (unsigned char *)s; *p; p++) {
        *p = (unsigned char)tolower(*p);
    }
    return s;
}