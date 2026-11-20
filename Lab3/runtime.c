#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>

#ifndef _WIN32
#include <spawn.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/file.h>
#endif


#ifdef _WIN32

static DWORD WINAPI thread_wrapper(LPVOID arg)
{
    ThreadFunction *function = (ThreadFunction *)arg;

    ThreadFunction run = *function;
    free(function);

    run();

    return 0;
}

#else

static void *thread_wrapper(void *arg)
{
    ThreadFunction *function = (ThreadFunction *)arg;

    ThreadFunction run = *function;
    free(function);

    run();

    return NULL;
}

#endif


int thread_start(Thread *thread, ThreadFunction function)
{
    ThreadFunction *data = malloc(sizeof(ThreadFunction));

    if (data == NULL)
    {
        return -1;
    }

    *data = function;

#ifdef _WIN32

    *thread = CreateThread(NULL, 0, thread_wrapper, data, 0, NULL);

    if (*thread == NULL)
    {
        free(data);
        return -1;
    }

#else

    if (pthread_create(thread, NULL, thread_wrapper, data) != 0)
    {
        free(data);
        return -1;
    }

#endif

    return 0;
}


int process_start(Process *process, const char *program, const char *argument)
{
#ifdef _WIN32
    STARTUPINFOA startup = {0};
    PROCESS_INFORMATION info = {0};

    startup.cb = sizeof(startup);

    char command[1024];
    int length = snprintf(command, sizeof(command), "\"%s\" \"%s\"", program, argument);

    if (length < 0 || (size_t)length >= sizeof(command))
    {
        return -1;
    }

    if (!CreateProcessA(program, command, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &info))
    {
        return -1;
    }

    CloseHandle(info.hThread);
    *process = info.hProcess;
#else
    char *const argv[] = {(char *)program, (char *)argument, NULL};
    extern char **environ;

    if (posix_spawnp(process, program, NULL, NULL, argv, environ) != 0)
    {
        return -1;
    }
#endif

    return 0;
}


int process_is_running(Process *process)
{
#ifdef _WIN32
    DWORD result = WaitForSingleObject(*process, 0);

    if (result == WAIT_TIMEOUT)
    {
        return 1;
    }

    if (result == WAIT_OBJECT_0)
    {
        CloseHandle(*process);
        *process = NULL;
        return 0;
    }

    return -1;
#else
    pid_t result = waitpid(*process, NULL, WNOHANG);

    if (result == 0)
    {
        return 1;
    }

    if (result == *process)
    {
        *process = 0;
        return 0;
    }

    return -1;
#endif
}


int shared_memory_open(SharedMemory *memory, void **address, int *created)
{
#ifdef _WIN32
    *memory = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(int), "Local\\Lab3Counter");

    if (*memory == NULL)
    {
        return -1;
    }

    *created = (GetLastError() != ERROR_ALREADY_EXISTS);

    *address = MapViewOfFile(*memory, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(int));

    if (*address == NULL)
    {
        CloseHandle(*memory);
        return -1;
    }
#else
    *memory = shm_open("/lab3_counter", O_CREAT | O_EXCL | O_RDWR, 0600);

    if (*memory != -1)
    {
        *created = 1;

        if (ftruncate(*memory, sizeof(int)) != 0)
        {
            close(*memory);
            shm_unlink("/lab3_counter");
            return -1;
        }
    }
    else
    {
        if (errno != EEXIST)
        {
            return -1;
        }

        *created = 0;
        *memory = shm_open("/lab3_counter", O_RDWR, 0600);

        if (*memory == -1)
        {
            return -1;
        }
    }

    *address = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, *memory, 0);

    if (*address == MAP_FAILED)
    {
        close(*memory);
        return -1;
    }
#endif

    return 0;
}


void shared_memory_close(SharedMemory *memory, void *address)
{
#ifdef _WIN32
    UnmapViewOfFile(address);
    CloseHandle(*memory);
#else
    munmap(address, sizeof(int));
    close(*memory);
#endif
}


int mutex_open(Mutex *mutex)
{
#ifdef _WIN32
    *mutex = CreateMutexA(NULL, FALSE, "Local\\Lab3CounterMutex");

    if (*mutex == NULL)
    {
        return -1;
    }
#else
    *mutex = sem_open("/lab3_counter_mutex", O_CREAT, 0600, 1);

    if (*mutex == SEM_FAILED)
    {
        return -1;
    }
#endif

    return 0;
}


int mutex_lock(Mutex *mutex)
{
#ifdef _WIN32
    DWORD result = WaitForSingleObject(*mutex, INFINITE);

    if (result != WAIT_OBJECT_0)
    {
        if (result == WAIT_ABANDONED)
        {
            ReleaseMutex(*mutex);
        }

        return -1;
    }
#else
    while (sem_wait(*mutex) != 0)
    {
        if (errno != EINTR)
        {
            return -1;
        }
    }
#endif

    return 0;
}


int mutex_unlock(Mutex *mutex)
{
#ifdef _WIN32
    if (!ReleaseMutex(*mutex))
    {
        return -1;
    }
#else
    if (sem_post(*mutex) != 0)
    {
        return -1;
    }
#endif

    return 0;
}


void mutex_close(Mutex *mutex)
{
#ifdef _WIN32
    CloseHandle(*mutex);
#else
    sem_close(*mutex);
#endif
}


int leader_open(LeaderLock *lock)
{
#ifdef _WIN32
    *lock = CreateMutexA(NULL, FALSE, "Local\\Lab3Leader");

    if (*lock == NULL)
    {
        return -1;
    }
#else
    *lock = open("/tmp/lab3_leader.lock", O_CREAT | O_RDWR, 0600);

    if (*lock == -1)
    {
        return -1;
    }
#endif

    return 0;
}


int leader_trylock(LeaderLock *lock)
{
#ifdef _WIN32
    DWORD result = WaitForSingleObject(*lock, 0);

    if (result == WAIT_OBJECT_0 || result == WAIT_ABANDONED)
    {
        return 1;
    }

    if (result == WAIT_TIMEOUT)
    {
        return 0;
    }

    return -1;
#else
    if (flock(*lock, LOCK_EX | LOCK_NB) == 0)
    {
        return 1;
    }

    if (errno == EWOULDBLOCK || errno == EAGAIN)
    {
        return 0;
    }

    return -1;
#endif
}