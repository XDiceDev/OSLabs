#ifndef PROCESS_H
#define PROCESS_H

#ifdef _WIN32
#include <windows.h>
typedef HANDLE Process;
#else
#include <sys/types.h>
typedef pid_t Process;
#endif

int process_start(Process *process, const char *program);
int process_wait(Process process, unsigned long *exit_code);

#endif