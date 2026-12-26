/*

File: net_wrapper.h

Description: Linux and Windows compability.

*/

#pragma once

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "console.h"



#ifdef _WIN32
    #include <winsock2.h>
    #include <Windows.h>
    #include <ws2tcpip.h>

    typedef SOCKET socket_t;
#else
    #include <sys/socket.h>
    #include <sys/select.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <errno.h>
    #include <signal.h>

    #define INVALID_SOCKET (-1)
    #define SOCKET_ERROR (-1)

    typedef int socket_t;

#endif

int net_init(void);
void net_cleanup(void);
void net_close(socket_t socket);
int net_lasterror(void);
void net_error(const char* msg);
void net_cstring(uint8_t* start, size_t len);
void setsignalhandler(void(*func)(int signal));