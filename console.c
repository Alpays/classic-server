#include "console.h"

void warnMessage(const char* f, ...)
{
    va_list args;
    va_start(args, f);
    printf(COLOR_YELLOW "[WARNING] " COLOR_RESET);
    vprintf(f, args);
    printf("\n");
    va_end(args);
}

void errMessage(const char* f, ...)
{
    va_list args;
    va_start(args, f);
    printf(COLOR_RED "[ERROR] " COLOR_RESET);
    vprintf(f, args);
    printf("\n");
    va_end(args);
}

void infMessage(const char* f, ...)
{
    va_list args;
    va_start(args, f);
    printf(COLOR_GREEN "[INFO] " COLOR_RESET);
    vprintf(f, args);
    printf("\n");
    va_end(args);
}