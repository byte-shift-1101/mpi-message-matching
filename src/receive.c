#include "../include/components.h"

Receive* create_receive(int rank, int source, int tag, double timestamp) {
    Receive *receive = (Receive*) malloc(sizeof(Receive));
    if (receive == NULL) {
        fprintf(stderr, "Memory allocation failed for Receive\n");
        return NULL;
    }

    receive -> rank = rank;
    receive -> source = source;
    receive -> tag = tag;
    receive -> timestamp = timestamp;
    receive -> sequenceID = 0;
    memset(receive -> booking, false, sizeof(receive -> booking));
    return receive;
}

void post_receive(Process *process, Receive *receive) {
    
    process->stats.totalReceives++;

    // Here you would add the receive to the appropriate data structure
    // For simplicity, we will just print the receive details
    printf("Process %d posting receive from %d with tag %d at time %.2f\n",
           process->rank, receive->source, receive->tag, receive->timestamp);

    if (receive->source != WILDCARD && receive->tag != WILDCARD) {

    } else if (receive->source != WILDCARD) {

    } else if (receive->tag != WILDCARD) {

    } else {
        
    }
}