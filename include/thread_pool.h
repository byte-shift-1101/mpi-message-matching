#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include "components.h"

typedef struct {
    pthread_t threads[THREAD_COUNT];
    Message *messages[THREAD_COUNT];
    pthread_mutex_t mutex;
    pthread_cond_t allDone;
    int activeCount;
} ThreadPool;

void* worker(void* arg);
void init_thread_pool(ThreadPool* pool, Process *ranks, int rankCount);
void ThreadMessages(ThreadPool *pool, Message *messages[THREAD_COUNT], int count);

#endif