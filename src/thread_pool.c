#include "../include/thread_pool.h"

Process *processes;
int processCount;

void* worker(void* arg) {
    ThreadArgs *args = (ThreadArgs*) arg;
    ThreadPool *pool = args -> pool;
    int threadIndex = args -> threadIndex;

    while (1) {
        pthread_mutex_lock(&pool -> mutex);
        while (pool -> messages[threadIndex] == NULL) {
            pthread_cond_wait(&pool -> assignedMessages, &pool -> mutex);
        }
        pthread_mutex_unlock(&pool -> mutex);

        Message *message = pool -> messages[threadIndex];
        // printf("Thread %d:  %s\n", threadIndex, MessageInfo(message));

        // Process message
        int destinationRank = message -> destination;
        int destinationIndex = GetProcessIndexFromRank(destinationRank, processes, processCount);
        if (destinationIndex >= 0 && destinationIndex < processCount) {
            send_message(&processes[destinationIndex], pool -> messages[threadIndex], args);
        } else {
            // Invalid destination: mark this thread as matched so it won't be resent
            pthread_mutex_lock(&pool->mutex);
            pool->matched[threadIndex] = true;
            pthread_mutex_unlock(&pool->mutex);
        }

        // Signal finishing of current message: update shared state under mutex
        pthread_mutex_lock(&pool -> mutex);
        pool -> messages[threadIndex] = NULL;
        pool -> activeCount--;
        if (pool -> activeCount == 0) pthread_cond_signal(&pool -> allDone);
        pthread_mutex_unlock(&pool -> mutex);
    }

    return NULL;
}

void init_thread_pool(ThreadPool* pool, Process *ranks, int rankCount) {
    pthread_mutex_init(&pool -> mutex, NULL);
    pthread_cond_init(&pool -> allDone, NULL);
    pthread_cond_init(&pool -> assignedMessages, NULL);
    pthread_cond_init(&pool -> allBooked, NULL);
    pthread_cond_init(&pool -> conflictResolved, NULL);
    pthread_cond_init(&pool -> threadBooked, NULL);
    pool -> slowPath = false;
    pool -> activeCount = 0;
    pool -> bookingsLeft = 0;
    pool -> bookedFT = createFenwickTree(THREAD_COUNT);

    for (int i = 0; i < THREAD_COUNT; ++i) {
        pool -> messages[i] = NULL;
        pool -> matched[i] = false;

        ThreadArgs *args = (ThreadArgs*) malloc(sizeof(ThreadArgs));
        args -> pool = pool;
        args -> threadIndex = i;
        pthread_create(&pool -> threads[i], NULL, worker, args);
    }

    processes = ranks;
    processCount = rankCount;
}

void ThreadMessages(ThreadPool *pool, Message *messages[THREAD_COUNT], int count) {
    // Send messages
    pthread_mutex_lock(&pool -> mutex);
    for (int i = 0; i < THREAD_COUNT; ++i) {
        pool->matched[i] = false;
        pool->messages[i] = NULL;
    }
    if (pool->bookedFT) resetFenwickTree(pool->bookedFT);

    unsigned int hashes[THREAD_COUNT], hashesCount[THREAD_COUNT];
    int hashesNum = 0;
    for (int i = 0; i < count; ++i) {
        pool->messages[i] = messages[i];
        pool->matched[i] = false;

        int index = -1;
        if (Contains(pool -> messages[i] -> hash, (int*)hashes, THREAD_COUNT, &index)) {
            pool -> earlyCheck[i] = hashesCount[index];
            hashesCount[index]++;
        } else {
            pool -> earlyCheck[i] = 0;
            hashesCount[hashesNum] = 1;
            hashes[hashesNum++] = pool -> messages[i] -> hash;
        }
    }

    pool -> activeCount = count;
    pool -> bookingsLeft = count;
    pthread_cond_broadcast(&pool -> assignedMessages);
    pthread_mutex_unlock(&pool -> mutex);

    // Wait for all to finish
    pthread_mutex_lock(&pool -> mutex);
    while (pool -> activeCount > 0) {
        pthread_cond_wait(&pool -> allDone, &pool -> mutex);
    }
    pthread_mutex_unlock(&pool -> mutex);

    if (pool -> slowPath) {
        pool -> slowPath = false;

        Message *resendMessages[THREAD_COUNT];
        int resendCount = 0;
        for (int i = 0; i < count; i++) {
            if (!pool->matched[i] && messages[i] != NULL) {
                resendMessages[resendCount++] = messages[i];
            }
        }
        if (resendCount > 0) {
            ThreadMessages(pool, resendMessages, resendCount);
        }
    }

    // printf("\nThread pool: All messages in batch processed.\n\n");
}