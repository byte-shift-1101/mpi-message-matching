#include "../include/components.h"
#include "../include/thread_pool.h"

Receive* create_receive(int rank, int source, int tag, double timestamp) {
    Receive *receive = (Receive*) malloc(sizeof(Receive));
    if (receive == NULL) {
        fprintf(stderr, "Memory allocation failed for Receive\n");
        return NULL;
    }

    init_receive(receive, rank, source, tag, timestamp);
    return receive;
}

void init_receive(Receive *receive, int rank, int source, int tag, double timestamp) {
    if (receive == NULL) return;

    receive -> rank = rank;
    receive -> source = source;
    receive -> tag = tag;
    receive -> timestamp = timestamp;
    receive -> sequenceID = 0;
    /* Initialize Fenwick tree for bookings (all zeros) */
    receive -> booking = createFenwickTree(THREAD_COUNT);
}

R_Node* EarliestReceive(R_Node *noW_receive, R_Node *sourceW_receive, R_Node *tagW_receive, R_Node *bothW_receive, int threadIndex, int *earliestIndex) {
    int index = -1;
    double earliestTime = __DBL_MAX__;
    R_Node *earliest = NULL;
    /* Check each node defensively: node must be non-NULL and node->receive must be non-NULL */
    if (noW_receive != NULL && noW_receive->receive != NULL) {
        // Skip this candidate if any lower-index thread has already booked it
        if (!booking_any_before(noW_receive->receive, threadIndex)) {
            double t = noW_receive->receive->timestamp;
            if (t < earliestTime) {
                earliest = noW_receive;
                earliestTime = t;
                index = 0;
            }
        }
    }

    if (sourceW_receive != NULL && sourceW_receive->receive != NULL) {
        if (!booking_any_before(sourceW_receive->receive, threadIndex)) {
            double t = sourceW_receive->receive->timestamp;
            if (t < earliestTime) {
                earliest = sourceW_receive;
                earliestTime = t;
                index = 1;
            }
        }
    }

    if (tagW_receive != NULL && tagW_receive->receive != NULL) {
        if (!booking_any_before(tagW_receive->receive, threadIndex)) {
            double t = tagW_receive->receive->timestamp;
            if (t < earliestTime) {
                earliest = tagW_receive;
                earliestTime = t;
                index = 2;
            }
        }
    }

    if (bothW_receive != NULL && bothW_receive->receive != NULL) {
        if (!booking_any_before(bothW_receive->receive, threadIndex)) {
            double t = bothW_receive->receive->timestamp;
            if (t < earliestTime) {
                earliest = bothW_receive;
                earliestTime = t;
                index = 3;
            }
        }
    }

    *earliestIndex = index;
    return earliest;
}

void post_receive(Process *process, Receive *receive, ThreadPool *pool) {
    // printf("%d -> Receive: [%d, %d] @ %.3f\n",
    //     process -> rank,
    //     receive -> source,
    //     receive -> tag,
    //     receive -> timestamp
    // );

    pthread_mutex_lock(&pool -> mutex);
    process -> stats.totalReceives++;
    pthread_mutex_unlock(&pool -> mutex);

    Message *earlierMessage = M_LL_find(
        &process -> unexpectedMessages,
        receive -> source,
        receive -> tag
    );
    if (earlierMessage != NULL) {
        Matched(process, earlierMessage, receive, -1);
        // M_LL_display(&process -> unexpectedMessages, pool);
        return;
    }

    if (receive->source != WILDCARD && receive->tag != WILDCARD) {
        R_HT_insert(&process->noWildcardTable, receive);
    } else if (receive->source == WILDCARD && receive->tag != WILDCARD) {
        R_HT_insert(&process->sourceWildcardTable, receive);
    } else if (receive->source != WILDCARD && receive->tag == WILDCARD) {
        R_HT_insert(&process->tagWildcardTable, receive);
    } else {
        R_LL_insert(&process->bothWildcardList, receive);
    }
}

void AssignSequenceIDs(Process *processes, int processCount, Receive *receives, int receiveCount) {
    if (receives == NULL || receiveCount <= 0) return;

    Receive *previousReceive[processCount];
    for (int i = 0; i < processCount; i++) previousReceive[i] = NULL;

    for (int i = 0; i < receiveCount; i++) {
        Receive *currentReceive = &receives[i];
        int processIndex = GetProcessIndexFromRank(currentReceive -> rank, processes, processCount);

        if (previousReceive[processIndex] == NULL) {
            currentReceive -> sequenceID = 0;
        } else {
            currentReceive -> sequenceID = previousReceive[processIndex] -> sequenceID;
            if (!(currentReceive -> source == previousReceive[processIndex] -> source && currentReceive -> tag == previousReceive[processIndex] -> tag)) currentReceive -> sequenceID++;
        }
        previousReceive[processIndex] = currentReceive;
    }
}

char* ReceiveInfo(Receive *receive) {
    if (receive == NULL) return NULL;

    char *info = (char*) calloc(INFO_BUFFER_SIZE, sizeof(char));
    if (!info) {
        fprintf(stderr, "Memory allocation failed for ReceiveInfo\n");
        exit(EXIT_FAILURE);
    }

    sprintf(info, "R(%d @ %.3f): [%d, %d]",
        receive -> rank,
        receive -> timestamp,
        receive -> source,
        receive -> tag
    );
    return info;
}