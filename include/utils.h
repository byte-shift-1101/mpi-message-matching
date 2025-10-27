#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <pthread.h>
#include <semaphore.h>

#define HASH_TABLE_SIZE 1024
#define THREAD_COUNT 4
#define INFO_BUFFER_SIZE 256

static inline int min(int a, int b) {
    return (a < b) ? a : b;
}

static inline bool Contains(int element, int *arr, int length, int* index) {
    for (int i = 0; i < length; i++) {
        if (arr[i] == element) {
            if (index) *index = i;
            return true;
        }
    }
    return false;
}

static inline void Delay(double seconds) {
    struct timespec req, rem;
    req.tv_sec = (time_t) seconds;
    req.tv_nsec = (long) ((seconds - req.tv_sec) * 1e9);
    while (nanosleep(&req, &rem) == -1) req = rem;
}

#endif