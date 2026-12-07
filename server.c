/*
    Minecraft c0.30 server written in Pure C.

    Planned Features:
        - Better performance and less ram usage than Java server.
        - Compatible for Linux/Windows
        - Also legacy Windows support, should work perfect in WinXP or Win7.
        - Lua support for basic scripts.
        - Ability to create different world types.        
*/

#include "net_wrapper.h"
#include "protocol.h"
int main(void)
{
    if(net_init() != 0)
    {
        net_error("Startup failed.");
        return -1;
    }

    socket_t listenSc = socket(AF_INET, SOCK_STREAM, 0);

    if(listenSc == INVALID_SOCKET)
    {
        net_error("socket");
        net_cleanup();
        return -1;
    }

    struct sockaddr_in me;
    me.sin_family = AF_INET;
    me.sin_addr.s_addr = htonl(INADDR_ANY);
    me.sin_port = htons(25565);
    
    if(bind(listenSc, (struct sockaddr*)&me, sizeof me) == SOCKET_ERROR)
    {
        net_error("bind");
        net_close(listenSc);
        return -1;
    }

    if(listen(listenSc, SOMAXCONN) == SOCKET_ERROR)
    {
        net_error("listen");
        net_close(listenSc);
        return -1;
    }    

    printf("Minecraft server has been initialized in %d/tcp port.\n", ntohs(me.sin_port));

    while(1)
    {

    }

    return 0;
}