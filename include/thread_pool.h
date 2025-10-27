#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include "components.h"

#define OPTIM 1.1

typedef struct ThreadPool {
    pthread_t threads[THREAD_COUNT];
    Message *messages[THREAD_COUNT];
    bool matched[THREAD_COUNT];
    FenwickTree *bookedFT;
    int earlyCheck[THREAD_COUNT];
    pthread_mutex_t mutex;
    pthread_cond_t allDone, assignedMessages, allBooked, conflictResolved, threadBooked;
    int activeCount, bookingsLeft;
    bool slowPath;
} ThreadPool;

void* worker(void* arg);
void init_thread_pool(ThreadPool* pool, Process *ranks, int rankCount);
void ThreadMessages(ThreadPool *pool, Message *messages[THREAD_COUNT], int count);

typedef struct ThreadArgs {
    ThreadPool *pool;
    int threadIndex;
} ThreadArgs;

static inline bool matched_prefix_all(ThreadPool *pool, int threadIndex) {
    if (!pool || threadIndex <= 0) return true; // nothing before index 0
    if (!pool -> bookedFT) return false;
    int sum = queryFenwickTree(pool -> bookedFT, threadIndex);
    return sum == threadIndex;
}

#endif