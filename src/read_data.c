#include "../include/components.h"

#define MAX_LINE_LENGTH 256
#define INITIAL_READ_CAPACITY 64

const char* incomingMessagesFile = "../data/send_data.csv";
const char* postedReceivesFile = "../data/receive_data.csv";
const char* messageFormat = "%d,%d,%d,%d,%lf";
const char* receiveFormat = "%d,%d,%d,%lf";

Message* GetMessages(int *messageCount) {
    FILE* file = fopen(incomingMessagesFile, "r");
    if (file == NULL) {
        fprintf(stderr, "Error opening incoming messages file\n");
        return NULL;
    }

    size_t capacity = INITIAL_READ_CAPACITY;
    Message *messages = (Message*) calloc(capacity, sizeof(Message));
    if (messages == NULL) {
        fclose(file);
        return NULL;
    }

    char line[MAX_LINE_LENGTH];
    size_t count = 0;
    fgets(line, sizeof(line), file); // Column Names
    
    int source, destination, tag;
    double timestamp;
    while (fgets(line, sizeof(line), file)) {
        if (count >= capacity) {
            capacity *= 2;
            Message* temp = (Message*) realloc(messages, sizeof(Message) * capacity);
            if (temp == NULL) {
                free(messages);
                fclose(file);
                return NULL;
            }
            messages = temp;
        }

        if (sscanf(line, messageFormat, &source, &tag, NULL, &destination, &timestamp) == 5) {
            messages[count] = *create_message(source, destination, tag, timestamp);
            count++;
        }
    }

    fclose(file);
    *messageCount = count;
    return messages;
}

Receive* GetReceives(int *receiveCount) {
    FILE* file = fopen(postedReceivesFile, "r");
    if (file == NULL) {
        fprintf(stderr, "Error opening posted receives file\n");
        return NULL;
    }

    size_t capacity = INITIAL_READ_CAPACITY;
    Receive *receives = (Receive*) calloc(capacity, sizeof(Receive));
    if (receives == NULL) {
        fclose(file);
        return NULL;
    }

    char line[MAX_LINE_LENGTH];
    size_t count = 0;
    fgets(line, sizeof(line), file); // Column Names
    
    int rank, source, tag;
    double timestamp;
    while (fgets(line, sizeof(line), file)) {
        if (count >= capacity) {
            capacity *= 2;
            Receive* temp = (Receive*) realloc(receives, sizeof(Receive) * capacity);
            if (temp == NULL) {
                free(receives);
                fclose(file);
                return NULL;
            }
            receives = temp;
        }

        if (sscanf(line, receiveFormat, &rank, &source, &tag, &timestamp) == 4) {
            receives[count] = *create_receive(rank, source, tag, timestamp);
            count++;
        }
    }

    fclose(file);
    *receiveCount = count;
    return receives;
}
