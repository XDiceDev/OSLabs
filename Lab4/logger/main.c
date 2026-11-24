#include <stdio.h>
#include "port.h"
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>
#include <signal.h>

#define HOURLY_INTERVAL 3
#define DAILY_INTERVAL 10

#define LOG_RECORD_SIZE 64

#define LOG1_LIMIT 10
#define LOG2_LIMIT 5
#define LOG3_LIMIT 3

typedef struct
{
    double sum;
    int count;
    time_t start;
} Average;

typedef struct
{
    const char *path;
    size_t limit;
    size_t count;
    size_t next;
} Log;

volatile sig_atomic_t stop_requested = 0;


void get_current_time(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", local);
}


int init_log(Log *log)
{
    FILE *file = fopen(log->path, "a+b");

    if (file == NULL)
    {
        return -1;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return -1;
    }

    long size = ftell(file);

    if (fclose(file) != 0)
    {
        return -1;
    }

    if (size < 0 || size % LOG_RECORD_SIZE != 0)
    {
        return -1;
    }

    log->count = size / LOG_RECORD_SIZE;

    if (log->count > log->limit)
    {
        return -1;
    }

    log->next = log->count % log->limit;

    return 0;
}


int write_log(Log *log, const char *message)
{
    char time_buffer[32];
    get_current_time(time_buffer, sizeof(time_buffer));

    char record[LOG_RECORD_SIZE];

    int length = snprintf(record, sizeof(record), "[%s] %s", time_buffer, message);

    if (length < 0 || length >= LOG_RECORD_SIZE)
    {
        return -1;
    }

    memset(record + length, ' ', LOG_RECORD_SIZE - length - 1);

    record[LOG_RECORD_SIZE - 1] = '\n';

    FILE *file = fopen(log->path, "r+b");

    if (file == NULL)
    {
        return -1;
    }

    if (fseek(file, (long)(log->next * LOG_RECORD_SIZE), SEEK_SET) != 0)
    {
        fclose(file);
        return -1;
    }

    size_t written = fwrite(record, 1, LOG_RECORD_SIZE, file);

    if (fclose(file) != 0 || written != LOG_RECORD_SIZE)
    {
        return -1;
    }

    if (log->count < log->limit)
    {
        log->count++;
    }

    log->next = (log->next + 1) % log->limit;

    return 0;
}


int sort_log(Log *log)
{
    if (log->count < log->limit || log->next == 0)
    {
        return 0;
    }

    size_t size = log->count * LOG_RECORD_SIZE;
    size_t offset = log->next * LOG_RECORD_SIZE;

    char *buffer = malloc(size);

    if (buffer == NULL)
    {
        return -1;
    }

    FILE *file = fopen(log->path, "r+b");

    if (file == NULL)
    {
        free(buffer);
        return -1;
    }

    int result = -1;

    if (fread(buffer, 1, size, file) == size &&
        fseek(file, 0, SEEK_SET) == 0 &&
        fwrite(buffer + offset, 1, size - offset, file) == size - offset &&
        fwrite(buffer, 1, offset, file) == offset)
    {
        result = 0;
    }

    if (fclose(file) != 0)
    {
        result = -1;
    }

    free(buffer);

    if (result == 0)
    {
        log->next = 0;
    }

    return result;
}


int read_temperature(Port port, double *temperature)
{
    char buffer[32];
    size_t length = 0;
    int overflow = 0;

    while (!stop_requested)
    {
        char c;

        int received = port_read(port, &c, 1);

        if (received < 0)
        {
            return -1;
        }

        if (received == 0)
        {
            continue;
        }

        if (c == '\n')
        {
            buffer[length] = '\0';

            char *end;
            double value = strtod(buffer, &end);

            if (!overflow && end != buffer && *end == '\0' && isfinite(value))
            {
                *temperature = value;
                return 0;
            }

            length = 0;
            overflow = 0;
        }
        else if (length < sizeof(buffer) - 1)
        {
            buffer[length++] = c;
        }
        else
        {
            overflow = 1;
        }
    }
    return 1;
}


int update_average(Average *average, double temperature, time_t now, int interval, Log *log)
{
    if (average->count == 0)
    {
        average->start = now;
    }

    if (difftime(now, average->start) >= interval)
    {
        double value = average->sum / average->count;

        char message[32];
        snprintf(message, sizeof(message), "%.2f", value);

        if (write_log(log, message) != 0)
        {
            return -1;
        }

        average->sum = 0.0;
        average->count = 0;
        average->start = now;
    }

    average->sum += temperature;
    average->count++;

    return 0;
}


int receive_temperatures(Port port)
{
    Log log1 = {"log1.log", LOG1_LIMIT, 0, 0};
    Log log2 = {"log2.log", LOG2_LIMIT, 0, 0};
    Log log3 = {"log3.log", LOG3_LIMIT, 0, 0};

    if (init_log(&log1) != 0 ||
        init_log(&log2) != 0 ||
        init_log(&log3) != 0)
    {
        fprintf(stderr, "Cannot initialize log files\n");
        return -1;
    }

    Average hourly = {0};
    Average daily = {0};

    int result = 0;

    while (!stop_requested)
    {
        double temperature;

        int received = read_temperature(port, &temperature);

        if (stop_requested || received == 1)
        {
            break;
        }

        if (received == -1)
        {
            result = -1;
            break;
        }

        time_t now = time(NULL);

        char message[32];
        snprintf(message, sizeof(message), "%.2f", temperature);

        if (write_log(&log1, message) != 0 ||
            update_average(&hourly, temperature, now, HOURLY_INTERVAL, &log2) != 0 ||
            update_average(&daily, temperature, now, DAILY_INTERVAL, &log3) != 0)
        {
            result = -1;
            break;
        }
    }

    Log *logs[] = {&log1, &log2, &log3};

    for (int i = 0; i < 3; i++)
    {
        if (sort_log(logs[i]) != 0)
        {
            fprintf(stderr, "Cannot sort log: %s\n", logs[i]->path);
            result = -1;
        }
    }

    return result;
}


void request_stop(int signal_number)
{
    (void)signal_number;

    stop_requested = 1;
}


int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: logger <port>\n");
        return 1;
    }

    if (signal(SIGINT, request_stop) == SIG_ERR)
    {
        fprintf(stderr, "Cannot register signal handler\n");
        return 1;
    }

    Port port;

    if (port_open(&port, argv[1]) != 0)
    {
        fprintf(stderr, "Cannot open port: %s\n", argv[1]);
        return 1;
    }

    int result = receive_temperatures(port);

    port_close(port);

    if (result != 0)
    {
        fprintf(stderr, "Cannot process temperatures\n");
        return 1;
    }

    return 0;
}