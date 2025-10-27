#include "../include/components.h"
#include "../include/thread_pool.h"

Message* create_message(int source, int destination, int tag, double timestamp) {
    Message* message = (Message*) malloc(sizeof(Message));
    if (message == NULL) {
        fprintf(stderr, "Memory allocation failed for Message\n");
        exit(EXIT_FAILURE);
    }

    init_message(message, source, destination, tag, timestamp);
    return message;
}

void init_message(Message *message, int source, int destination, int tag, double timestamp) {
    if (message == NULL) return;

    message -> source = source;
    message -> destination = destination;
    message -> tag = tag;
    message -> timestamp = timestamp;
    message -> hash = hashFunction(source, tag);
}

void send_message(Process *process, Message *message, ThreadArgs *args) {
    if (!process || !message || !args) return;

    ThreadPool *pool = args->pool;
    int threadIndex = args->threadIndex;
    
    pthread_mutex_lock(&pool -> mutex);
    process -> stats.totalMessages++;
    pthread_mutex_unlock(&pool -> mutex);

    // pthread_mutex_lock(&pool -> mutex);
    R_Node *noW_receive = R_HT_find_using_hash(&process->noWildcardTable, message->hash);
    R_Node *tagW_receive = R_HT_find_using_hash(&process->tagWildcardTable, message->hash);
    R_Node *sourceW_receive = R_HT_find_using_hash(&process->sourceWildcardTable, message->hash);
    R_Node *bothW_receive = R_LL_find_using_hash(&process -> bothWildcardList, message -> hash);
    // pthread_mutex_unlock(&pool -> mutex);

    int selectedIndex = -1;
    R_Node *earliestReceive = EarliestReceive(noW_receive, sourceW_receive, tagW_receive, bothW_receive, threadIndex, &selectedIndex);
    if (selectedIndex == -1) {
        pthread_mutex_lock(&pool -> mutex);
        M_LL_insert(&process -> unexpectedMessages, message);
        pool -> bookingsLeft--;
        pool -> matched[threadIndex] = true;
        if (pool->bookedFT) updateFenwickTree(pool->bookedFT, threadIndex + 1, 1);
        pthread_cond_broadcast(&pool -> threadBooked);
        if (pool -> bookingsLeft == 0) {
            pthread_cond_broadcast(&pool -> allBooked);
        }
        pthread_mutex_unlock(&pool -> mutex);
        return;
    }

    Receive *receive = earliestReceive -> receive;
    pthread_mutex_lock(&pool -> mutex);
    booking_set(receive, threadIndex);
    pool -> bookingsLeft--;
    updateFenwickTree(pool -> bookedFT, threadIndex + 1, 1);

    pthread_cond_broadcast(&pool -> threadBooked);
    while (!matched_prefix_all(pool, threadIndex)) {
        pthread_cond_wait(&pool -> threadBooked, &pool -> mutex);
    }
    pthread_mutex_unlock(&pool -> mutex);

    bool hasConflict = false;
    int earliestIndex = threadIndex;
    for (int i = 0; i < threadIndex; i++) {
        if (booking_get(receive, i)) {
            earliestIndex = i;
            hasConflict = true;
            break;
        }
    }

    if (!hasConflict) {
        /* Perform match under pool mutex to avoid concurrent deletion */
        pthread_mutex_lock(&pool->mutex);
        Matched(process, message, receive, selectedIndex);
        pool->matched[threadIndex] = true;
        pthread_mutex_unlock(&pool->mutex);
        return;
    }

    if (earliestIndex == threadIndex) {
        pthread_mutex_lock(&pool -> mutex);
        Matched(process, message, receive, selectedIndex);
        pool -> matched[threadIndex] = true;

        R_Node *currentNode = earliestReceive;
        for (int i = earliestIndex + 1; i < THREAD_COUNT; i++) {
                if (booking_get(receive, i) &&
                currentNode -> next != NULL &&
                currentNode -> next -> receive != NULL &&
                currentNode -> next -> receive -> sequenceID == receive -> sequenceID)
            {
                currentNode = currentNode -> next;
                Matched(process, pool -> messages[i], currentNode -> receive, selectedIndex);
                pool -> matched[i] = true;
            } else {
                process->stats.conflicts++;
                process->stats.slowPathsTaken++;
                pool -> slowPath = true;
                break;
            }
        }
        pthread_cond_broadcast(&pool -> conflictResolved);
        pthread_mutex_unlock(&pool -> mutex);
    } else {
        pthread_mutex_lock(&pool -> mutex);
        while (pool -> matched[threadIndex] == false && pool -> slowPath == false) {
            pthread_cond_wait(&pool -> conflictResolved, &pool -> mutex);
        }
        pthread_mutex_unlock(&pool -> mutex);
    }
}

char* MessageInfo(Message *message) {
    if (message == NULL) return NULL;

    char *info = (char*) calloc(INFO_BUFFER_SIZE, sizeof(char));
    if (!info) {
        fprintf(stderr, "Memory allocation failed for MessageInfo\n");
        exit(EXIT_FAILURE);
    }

    sprintf(info, "M(%d @ %.3f): [%d, %d]",
        message -> destination,
        message -> timestamp,
        message -> source,
        message -> tag
    );
    return info;
}