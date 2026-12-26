/*

File: net_wrapper.c

Description: Linux and Windows compability. (Also uses older Windows functions for XP/7 support however not tested yet.)

*/

#include "compability_layer.h"

int net_init(void)
{
    #ifdef _WIN32
        WSADATA data;
        return WSAStartup(MAKEWORD(2,2), &data);
    #else
        signal(SIGPIPE, SIG_IGN);
        return 0;
    #endif
}

void net_cleanup(void)
{
    #ifdef _WIN32
        WSACleanup();
    #else
        return;
    #endif
}

void net_close(socket_t socket)
{
    #ifdef _WIN32
        closesocket(socket);
    #else
        close(socket);
    #endif
}

int net_lasterror(void)
{
    #ifdef _WIN32
        return WSAGetLastError();
    #else
        return errno;
    #endif
}

void net_error(const char* msg)
{
    #ifdef _WIN32
        errMessage("Network error: %s error code: %d", msg, WSAGetLastError());
    #else
        errMessage("Network error: %s error code: %d", msg, errno);
    #endif
}

void net_cstring(uint8_t* start, size_t len)
{
    for(int i = len; i > 0; --i)
    {
        if(start[i] == '\40')
            start[i] = '\0';
        else break;
    }
}

void setsignalhandler(void(*func)(int signal))
{
#ifdef _WIN32
    signal(SIGINT, func);
    signal(SIGTERM, func);
#else
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);

    sa.sa_handler = func;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
#endif    
}