#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

int main(void)
{
    puts("Child: working for 3 seconds...");
    fflush(stdout);
#ifdef _WIN32
    Sleep(3000);
#else
    sleep(3);
#endif
    puts("Child: finished, returning 7");
    return 7;
}