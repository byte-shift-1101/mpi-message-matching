#include "../include/components.h"
#include "../include/thread_pool.h"

Message* create_message(int source, int destination, int tag, double timestamp) {
    Message* message = (Message*) malloc(sizeof(Message));
    if (message != NULL) {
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
}

void send_message(Process *process, Message *message) {
    printf("Message -> %d: [%d, %d] @ %.3f\n",
        process -> rank,
        message -> source,
        message -> tag,
        message -> timestamp
    );

    Receive *noW_receive = R_HT_find(&process -> noWildcardTable, message -> source, message -> tag);
    Receive *tagW_receive = R_HT_find(&process -> tagWildcardTable, message -> source, message -> tag);
    Receive *sourceW_receive = R_HT_find(&process -> sourceWildcardTable, message -> source, message -> tag);
    Receive *bothW_receive = R_LL_find(&process -> bothWildcardList, message -> source, message -> tag);

    int selectedIndex = -1;
    Receive *earliestReceive = EarliestReceive(noW_receive, tagW_receive, sourceW_receive, bothW_receive, &selectedIndex);

    if (selectedIndex > -1) printf("\nMatched message [%d, %d] @ %.3f with receive from %d @ %.3f", earliestReceive -> source, earliestReceive -> tag, message -> timestamp, earliestReceive -> rank, earliestReceive -> timestamp);
    switch (selectedIndex) {
    case -1:
        M_LL_insert(&process -> unexpectedMessages, message);
        break;
    case 0:
        R_HT_delete(&process -> noWildcardTable, earliestReceive -> source, earliestReceive -> tag);
        R_HT_display(&process -> noWildcardTable);
        break;
    case 1:
        R_HT_delete(&process -> tagWildcardTable, earliestReceive -> source, earliestReceive -> tag);
        R_HT_display(&process -> tagWildcardTable);
        break;
    case 2:
        R_HT_delete(&process -> sourceWildcardTable, earliestReceive -> source, earliestReceive -> tag);
        R_HT_display(&process -> sourceWildcardTable);
        break;
    case 3:
        R_LL_delete(&process -> bothWildcardList, earliestReceive);
        R_LL_display(&process -> bothWildcardList);
        break;
    }
    if (selectedIndex > - 1) printf("\n");
}

void displayMessage(Message *message) {
    if (message == NULL) return;
    printf("Message(%d): [%d, %d] @ %f\n",
        message -> destination,
        message -> source,
        message -> tag,
        message -> timestamp
    );
}