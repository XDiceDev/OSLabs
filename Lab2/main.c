#include "process.h"
#include <stdio.h>

int main(int argc, char *argv[])
{
    Process child;
    unsigned long exit_code;

    if (argc != 2) {
        printf("Usage: %s PROGRAM\n", argv[0]);
        return 1;
    }

    if (process_start(&child, argv[1]) != 0) {
        puts("Error: cannot run or wait for the program.");
        return 1;
    }

    puts("Parent: child started; I can continue working.");
    fflush(stdout);

    if (process_wait(child, &exit_code) != 0) {
        puts("Error: cannot run or wait for the program.");
        return 1;
    }

    printf("Parent: child exit code = %lu\n", exit_code);
    return 0;
}