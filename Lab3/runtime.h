#ifndef RUNTIME_H
#define RUNTIME_H

#ifdef _WIN32
#include <windows.h>
typedef HANDLE Thread;
typedef HANDLE Process;
typedef HANDLE SharedMemory;
typedef HANDLE Mutex;
typedef HANDLE LeaderLock;
#else
#include <pthread.h>
#include <sys/types.h>
#include <semaphore.h>
typedef pthread_t Thread;
typedef pid_t Process;
typedef int SharedMemory;
typedef sem_t *Mutex;
typedef int LeaderLock;
#endif

typedef void (*ThreadFunction)(void);

int thread_start(Thread *thread, ThreadFunction function);
int process_start(Process *process, const char *program, const char *argument);
int process_is_running(Process *process);

int shared_memory_open(SharedMemory *memory, void **address, int *created);
void shared_memory_close(SharedMemory *memory, void *address);

int mutex_open(Mutex *mutex);
int mutex_lock(Mutex *mutex);
int mutex_unlock(Mutex *mutex);
void mutex_close(Mutex *mutex);

int leader_open(LeaderLock *lock);
int leader_trylock(LeaderLock *lock);

#endif