#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "port.h"


void sleep_ms(unsigned int milliseconds)
{
#ifdef _WIN32
    Sleep(milliseconds);
#else
    struct timespec delay;

    delay.tv_sec = milliseconds / 1000;
    delay.tv_nsec = (milliseconds % 1000) * 1000000L;

    nanosleep(&delay, NULL);
#endif
}


double generate_temperature(void)
{
    static double temperature = 22.0;

    double change = (rand() % 21 - 10) / 100.0;

    temperature += change;

    if (temperature > 30.0)
    {
        temperature = 30.0;
    }

    if (temperature < 15.0)
    {
        temperature = 15.0;
    }

    return temperature;
}


int send_temperatures(Port port)
{
    while (1)
    {
        double temperature = generate_temperature();

        char message[32];
        snprintf(message, sizeof(message), "%.2f\n", temperature);

        if (port_write(port, message) != 0)
        {
            return -1;
        }

        sleep_ms(1000);
    }
}


int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: simulator <port>\n");
        return 1;
    }

    Port port;

    if (port_open(&port, argv[1]) != 0)
    {
        fprintf(stderr, "Cannot open port: %s\n", argv[1]);
        return 1;
    }

    srand((unsigned int)time(NULL));

    int result = send_temperatures(port);

    port_close(port);

    if (result != 0)
    {
        fprintf(stderr, "Cannot write to port\n");
        return 1;
    }

    return 0;
}