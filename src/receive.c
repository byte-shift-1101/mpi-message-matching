#include "../include/components.h"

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
    memset(receive -> booking, false, sizeof(receive -> booking));
}

Receive* EarliestReceive(Receive *noW_receive, Receive *sourceW_receive, Receive *tagW_receive, Receive *bothW_receive, int *earliestIndex) {
    int index = -1;
    double earliestTime = __DBL_MAX__;
    Receive *earliest = NULL;

    if (noW_receive != NULL && earliestTime > noW_receive -> timestamp) {
        earliest = noW_receive;
        earliestTime = earliest -> timestamp;
        index = 0;
    }

    if (sourceW_receive != NULL && earliestTime > sourceW_receive -> timestamp) {
        earliest = sourceW_receive;
        earliestTime = earliest -> timestamp;
        index = 1;
    }

    if (tagW_receive != NULL && earliestTime > tagW_receive -> timestamp) {
        earliest = tagW_receive;
        earliestTime = earliest -> timestamp;
        index = 2;
    }

    if (bothW_receive != NULL && earliestTime > bothW_receive -> timestamp) {
        earliest = bothW_receive;
        earliestTime = earliest -> timestamp;
        index = 3;
    }

    *earliestIndex = index;
    return earliest;
}

void post_receive(Process *process, Receive *receive) {
    printf("%d -> Receive: [%d, %d] @ %.3f\n",
        process -> rank,
        receive -> source,
        receive -> tag,
        receive -> timestamp
    );

    Message *earlierMessage = M_LL_find(
        &process -> unexpectedMessages,
        receive -> source,
        receive -> tag
    );
    if (earlierMessage != NULL) {
        printf("\nMatched message [%d, %d] @ %.3f with receive by %d @ %.3f\n", receive -> source, receive -> tag, earlierMessage -> timestamp, receive -> rank, receive -> timestamp);
        M_LL_delete(&process -> unexpectedMessages, earlierMessage);
        M_LL_display(&process -> unexpectedMessages);
        printf("\n");
        return;
    }

    if (receive -> source != WILDCARD && receive -> tag != WILDCARD) {
        R_HT_insert(&process -> noWildcardTable, receive);
    } else if (receive -> source != WILDCARD) {
        R_HT_insert(&process -> tagWildcardTable, receive);
    } else if (receive -> tag != WILDCARD) {
        R_HT_insert(&process -> sourceWildcardTable, receive);
    } else {
        R_LL_insert(&process -> bothWildcardList, receive);
    }
}

void displayReceive(Receive *receive) {
    if (receive == NULL) return;
    printf("Receive(%d): [%d, %d] @ %f\n",
        receive -> rank,
        receive -> source,
        receive -> tag,
        receive -> timestamp
    );
}