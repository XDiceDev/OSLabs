#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#endif

#include "port.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

#ifndef _WIN32
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <errno.h>
#endif


int port_open(Port *port, const char *path)
{
#ifdef _WIN32
    char name[64];

    int length = snprintf(name, sizeof(name), "\\\\.\\%s", path);

    if (length < 0 || (size_t)length >= sizeof(name))
    {
        return -1;
    }

    *port = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);

    if (*port == INVALID_HANDLE_VALUE)
    {
        fprintf(stderr, "CreateFileA failed: %lu\n", GetLastError());
        return -1;
    }

    DCB settings = {0};
    settings.DCBlength = sizeof(settings);

    if (!GetCommState(*port, &settings))
    {
        fprintf(stderr, "GetCommState failed: %lu\n", GetLastError());
        port_close(*port);
        return -1;
    }

    settings.BaudRate = CBR_9600;
    settings.ByteSize = 8;
    settings.StopBits = ONESTOPBIT;
    settings.Parity = NOPARITY;

    settings.fBinary = TRUE;
    settings.fParity = FALSE;
    settings.fOutxCtsFlow = FALSE;
    settings.fOutxDsrFlow = FALSE;
    settings.fDsrSensitivity = FALSE;
    settings.fOutX = FALSE;
    settings.fInX = FALSE;
    settings.fNull = FALSE;
    settings.fErrorChar = FALSE;
    settings.fAbortOnError = FALSE;
    settings.fDtrControl = DTR_CONTROL_ENABLE;
    settings.fRtsControl = RTS_CONTROL_ENABLE;

    if (!SetCommState(*port, &settings))
    {
        fprintf(stderr, "SetCommState failed: %lu\n", GetLastError());
        port_close(*port);
        return -1;
    }

    COMMTIMEOUTS timeouts = {0};

    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 1000;
    timeouts.WriteTotalTimeoutConstant = 1000;

    if (!SetCommTimeouts(*port, &timeouts))
    {
        fprintf(stderr, "SetCommTimeouts failed: %lu\n", GetLastError());
        port_close(*port);
        return -1;
    }
#else
    *port = open(path, O_RDWR | O_NOCTTY);

    if (*port == -1)
    {
        return -1;
    }

    struct termios settings;

    if (tcgetattr(*port, &settings) != 0)
    {
        port_close(*port);
        return -1;
    }

    cfmakeraw(&settings);

    settings.c_cflag |= CLOCAL | CREAD;
    settings.c_cflag &= ~CSTOPB;
    settings.c_iflag &= ~(IXOFF | IXANY);

#ifdef CRTSCTS
    settings.c_cflag &= ~CRTSCTS;
#endif

    settings.c_cc[VMIN] = 0;
    settings.c_cc[VTIME] = 10;

    if (cfsetispeed(&settings, B9600) != 0 ||
        cfsetospeed(&settings, B9600) != 0 ||
        tcsetattr(*port, TCSANOW, &settings) != 0)
    {
        port_close(*port);
        return -1;
    }
#endif

    return 0;
}


int port_write(Port port, const char *message)
{
    size_t remaining = strlen(message);

    if (remaining > INT_MAX)
    {
        return -1;
    }

    while (remaining > 0)
    {
#ifdef _WIN32
        DWORD written;

        if (!WriteFile(port, message, (DWORD)remaining, &written, NULL))
        {
            return -1;
        }
#else
        ssize_t written = write(port, message, remaining);

        if (written < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return -1;
        }
#endif

        if (written == 0)
        {
            return -1;
        }

        message += written;
        remaining -= written;
    }

    return 0;
}


int port_read(Port port, char *buffer, size_t size)
{
    if (size > INT_MAX)
    {
        return -1;
    }

#ifdef _WIN32
    DWORD received;

    if (!ReadFile(port, buffer, (DWORD)size, &received, NULL))
    {
        return -1;
    }
#else
    ssize_t received;

    do
    {
        received = read(port, buffer, size);
    }
    while (received < 0 && errno == EINTR);

    if (received < 0)
    {
        return -1;
    }
#endif

    return (int)received;
}


void port_close(Port port)
{
#ifdef _WIN32
    CloseHandle(port);
#else
    close(port);
#endif
}