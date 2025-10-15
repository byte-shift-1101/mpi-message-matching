#include "../include/components.h"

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
    // Increment total messages sent
    process->stats.totalMessages++;

    // Here you would add the message to the appropriate data structure
    // For simplicity, we will just print the message details
    printf("Process %d sending message to %d with tag %d at time %.2f\n",
           process->rank, message->destination, message->tag, message->timestamp);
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