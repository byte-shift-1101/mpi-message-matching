#include "../include/thread_pool.h"

Process *processes;
int processCount;

void* worker(void* arg) {
    ThreadPool *pool = (ThreadPool*) arg;
    int threadIndex;

    pthread_mutex_lock(&pool -> mutex);
    threadIndex = pool -> activeCount;
    pool -> activeCount++;
    pthread_mutex_unlock(&pool -> mutex);

    while (1) {
        // If no message, sleep and re-try
        if (pool -> messages[threadIndex] == NULL) {
            Delay(0.001);
            continue;
        }

        Message *message = pool -> messages[threadIndex];
        printf("Thread %d:  M(%d)[%d, %d]\n", threadIndex, message -> destination, message -> source, message -> tag);

        // Process message
        int destinationRank = message -> destination;
        int destinationIndex = GetProcessIndexFromRank(destinationRank, processes, processCount);
        send_message(&processes[destinationIndex], pool -> messages[threadIndex]);
        
        // Signal finishing of current message
        pool -> messages[threadIndex] = NULL;
        pthread_mutex_lock(&pool -> mutex);
        pool -> activeCount--;
        if (pool -> activeCount == 0) pthread_cond_signal(&pool -> allDone);
        pthread_mutex_unlock(&pool -> mutex);
    }

    return NULL;
}

void init_thread_pool(ThreadPool* pool, Process *ranks, int rankCount) {
    pthread_mutex_init(&pool -> mutex, NULL);
    pthread_cond_init(&pool -> allDone, NULL);
    pool -> activeCount = 0;

    for (int i = 0; i < THREAD_COUNT; ++i) {
        pool -> messages[i] = NULL;
        pthread_create(&pool -> threads[i], NULL, worker, pool);
    }

    processes = ranks;
    processCount = rankCount;
}

void ThreadMessages(ThreadPool *pool, Message *messages[THREAD_COUNT], int count) {
    // Send messages
    pthread_mutex_lock(&pool -> mutex);
    for (int i = 0; i < count; ++i) pool -> messages[i] = messages[i];
    pool -> activeCount = count;
    pthread_mutex_unlock(&pool -> mutex);

    // Wait for all to finish
    pthread_mutex_lock(&pool -> mutex);
    while (pool -> activeCount > 0) pthread_cond_wait(&pool -> allDone, &pool -> mutex);
    pthread_mutex_unlock(&pool -> mutex);
}