#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <time.h>
#include "runtime.h"
#include <string.h>
#include <stdlib.h>

int *counter;
SharedMemory counter_memory;
Mutex counter_mutex;

int counter_initialized = 0;

const char *program_path;

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif


unsigned long get_process_id(void)
{
#ifdef _WIN32
    return (unsigned long)GetCurrentProcessId();
#else
    return (unsigned long)getpid();
#endif
}


void get_current_time(char *buffer, size_t size)
{
    int year, month, day;
    int hour, minute, second, milliseconds;

#ifdef _WIN32
    SYSTEMTIME st;
    GetLocalTime(&st);

    year = st.wYear;
    month = st.wMonth;
    day = st.wDay;
    hour = st.wHour;
    minute = st.wMinute;
    second = st.wSecond;
    milliseconds = st.wMilliseconds;
#else
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);

    struct tm local;
    localtime_r(&ts.tv_sec, &local);

    year = local.tm_year + 1900;
    month = local.tm_mon + 1;
    day = local.tm_mday;
    hour = local.tm_hour;
    minute = local.tm_min;
    second = local.tm_sec;
    milliseconds = ts.tv_nsec / 1000000;
#endif

    snprintf(buffer, size,
             "%04d-%02d-%02d %02d:%02d:%02d.%03d",
             year, month, day,
             hour, minute, second, milliseconds);
}


void write_log(const char *message)
{
    char time_buffer[64];
    get_current_time(time_buffer, sizeof(time_buffer));

    FILE *log = fopen("log.txt", "a");

    if (log == NULL)
    {
        printf("Cannot open log file\n");
        return;
    }

    fprintf(log, "[%s] PID: %lu, %s\n",
            time_buffer, (unsigned long)get_process_id(), message);

    fclose(log);
}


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


int init_counter(void)
{
    void *address;
    int created;

    if (mutex_open(&counter_mutex) != 0)
    {
        return -1;
    }

    if (mutex_lock(&counter_mutex) != 0)
    {
        mutex_close(&counter_mutex);
        return -1;
    }

    if (shared_memory_open(&counter_memory, &address, &created) != 0)
    {
        mutex_unlock(&counter_mutex);
        mutex_close(&counter_mutex);
        return -1;
    }

    counter = address;

    if (created)
    {
        *counter = 0;
    }

    if (mutex_unlock(&counter_mutex) != 0)
    {
        shared_memory_close(&counter_memory, counter);
        mutex_close(&counter_mutex);
        return -1;
    }

    return 0;
}


void lock_counter(void)
{
    if (mutex_lock(&counter_mutex) != 0)
    {
        fprintf(stderr, "Cannot lock counter mutex\n");
        exit(EXIT_FAILURE);
    }
}


void unlock_counter(void)
{
    if (mutex_unlock(&counter_mutex) != 0)
    {
        fprintf(stderr, "Cannot unlock counter mutex\n");
        exit(EXIT_FAILURE);
    }
}


int get_counter(void)
{
    lock_counter();

    int value = *counter;

    unlock_counter();

    return value;
}


void set_counter(int value)
{
    lock_counter();

    *counter = value;

    unlock_counter();
}


void add_counter(int value)
{
    lock_counter();

    *counter += value;

    unlock_counter();
}


void multiply_counter(int value)
{
    lock_counter();

    *counter *= value;

    unlock_counter();
}


void divide_counter(int value)
{
    lock_counter();

    *counter /= value;

    unlock_counter();
}


void cleanup_counter(void)
{
    if (counter_initialized)
    {
        shared_memory_close(&counter_memory, counter);
        mutex_close(&counter_mutex);
        counter_initialized = 0;
    }
}


void counter_thread(void)
{
    while (1)
    {
        sleep_ms(300);
        add_counter(1);
    }
}


void logger_thread(void)
{
    while (1)
    {
        sleep_ms(1000);

        int value = get_counter();

        char message[128];
        snprintf(message, sizeof(message), "Counter: %d", value);

        write_log(message);
    }
}


void input_loop(void)
{
    int value;

    while (1)
    {
        printf("Enter counter value: ");

        int result = scanf("%d", &value);

        if (result == 1)
        {
            set_counter(value);
            printf("Counter set to %d\n", value);
        }
        else if (result == EOF)
        {
            break;
        }
        else
        {
            printf("Invalid input\n");

            int c;
            while ((c = getchar()) != '\n' && c != EOF)
            {
            }

            if (c == EOF)
            {
                break;
            }
        }
    }
}


void spawner_thread(void)
{
    Process child1;
    Process child2;

    int child1_started = 0;
    int child2_started = 0;

    while (1)
    {
        sleep_ms(3000);

        if (child1_started)
        {
            int result = process_is_running(&child1);

            if (result == 0)
            {
                child1_started = 0;
            }
            else if (result == -1)
            {
                write_log("Cannot check child 1");
                continue;
            }
        }

        if (child2_started)
        {
            int result = process_is_running(&child2);

            if (result == 0)
            {
                child2_started = 0;
            }
            else if (result == -1)
            {
                write_log("Cannot check child 2");
                continue;
            }
        }

        if (child1_started || child2_started)
        {
            write_log("Previous children are still running, skipping launch");
            continue;
        }

        if (process_start(&child1, program_path, "child1") == 0)
        {
            child1_started = 1;
        }
        else
        {
            write_log("Cannot start child 1");
        }

        if (process_start(&child2, program_path, "child2") == 0)
        {
            child2_started = 1;
        }
        else
        {
            write_log("Cannot start child 2");
        }
    }
}


void child1(void)
{
    write_log("Child 1 started");

    add_counter(10);

    write_log("Child 1 finished");
}


void child2(void)
{
    write_log("Child 2 started");

    multiply_counter(2);

    sleep_ms(2000);

    divide_counter(2);

    write_log("Child 2 finished");
}


void leader_thread(void)
{
    LeaderLock lock;

    if (leader_open(&lock) != 0)
    {
        fprintf(stderr, "Cannot open leader lock\n");
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        int result = leader_trylock(&lock);

        if (result == -1)
        {
            fprintf(stderr, "Cannot acquire leader lock\n");
            exit(EXIT_FAILURE);
        }

        if (result == 1)
        {
            break;
        }

        sleep_ms(1000);
    }

    write_log("Process became leader");

    Thread logger;
    Thread spawner;

    if (thread_start(&logger, logger_thread) != 0)
    {
        fprintf(stderr, "Cannot start logger thread\n");
        exit(EXIT_FAILURE);
    }

    if (thread_start(&spawner, spawner_thread) != 0)
    {
        fprintf(stderr, "Cannot start spawner thread\n");
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        sleep_ms(1000);
    }
}


int main(int argc, char *argv[])
{
    if (init_counter() != 0)
    {
        printf("Cannot initialize shared counter\n");
        return 1;
    }

    counter_initialized = 1;

    if (atexit(cleanup_counter) != 0)
    {
        cleanup_counter();
        printf("Cannot register cleanup function\n");
        return 1;
    }

    if (argc > 1)
    {
        if (strcmp(argv[1], "child1") == 0)
        {
            child1();
            return 0;
        }

        if (strcmp(argv[1], "child2") == 0)
        {
            child2();
            return 0;
        }
    }

    write_log("Process started");

    program_path = argv[0];

    Thread counter;
    Thread leader;

    if (thread_start(&counter, counter_thread) != 0)
    {
        printf("Cannot start counter thread\n");
        return 1;
    }

    if (thread_start(&leader, leader_thread) != 0)
    {
        printf("Cannot start leader thread\n");
        return 1;
    }

    input_loop();
}