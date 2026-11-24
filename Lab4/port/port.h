#ifndef PORT_H
#define PORT_H

#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
typedef HANDLE Port;
#else
typedef int Port;
#endif


int port_open(Port *port, const char *path);
int port_write(Port port, const char *message);
int port_read(Port port, char *buffer, size_t size);
void port_close(Port port);

#endif