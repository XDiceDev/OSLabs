#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "process.h"

#ifndef _WIN32
#include <spawn.h>
#include <sys/wait.h>
extern char **environ;
#endif

int process_start(Process *process, const char *program)
{
#ifdef _WIN32
    STARTUPINFOA startup = {0};
    PROCESS_INFORMATION info = {0};
    startup.cb = sizeof(startup);
    if (!CreateProcessA(program, NULL, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &info))
        return -1;
    CloseHandle(info.hThread);
    *process = info.hProcess;
#else
    char *args[] = {(char *)program, NULL};
    if (posix_spawnp(process, program, NULL, NULL, args, environ) != 0)
        return -1;
#endif
    return 0;
}

int process_wait(Process process, unsigned long *exit_code)
{
#ifdef _WIN32
    DWORD code;
    int ok = WaitForSingleObject(process, INFINITE) == WAIT_OBJECT_0 && GetExitCodeProcess(process, &code);
    CloseHandle(process);
    if (!ok)
        return -1;
    *exit_code = code;
#else
    int status;
    if (waitpid(process, &status, 0) == -1 || !WIFEXITED(status))
        return -1;
    *exit_code = WEXITSTATUS(status);
#endif
    return 0;
}