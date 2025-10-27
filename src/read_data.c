#include "../include/components.h"

#define MAX_LINE_LENGTH 256
#define INITIAL_READ_CAPACITY 64

const char* incomingMessagesFile = "./data/send_data.csv";
const char* postedReceivesFile = "./data/receive_data.csv";
// const char* incomingMessagesFile = "./data/sample_message.csv";
// const char* postedReceivesFile = "./data/sample_receive.csv";
const char* dataFormat = "%d,%d,%d,%lf";

int MessageTimestampComparator(const void *a, const void *b) {
    return ((Message*) a) -> timestamp > ((Message*) b) -> timestamp;
}

int ReceiveTimestampComparator(const void *a, const void *b) {
    return ((Receive*) a) -> timestamp > ((Receive*) b) -> timestamp;
}

Message* GetMessages(int *messageCount) {
    FILE* file = fopen(incomingMessagesFile, "r");
    if (file == NULL) {
        fprintf(stderr, "Error opening incoming messages file\n");
        return NULL;
    }

    size_t capacity = INITIAL_READ_CAPACITY;
    Message *messages = (Message*) calloc(capacity, sizeof(Message));
    if (messages == NULL) {
        printf("Memory allocation failed for messages array\n");
        fclose(file);
        return NULL;
    }

    char line[MAX_LINE_LENGTH];
    size_t count = 0;
    fgets(line, sizeof(line), file); // Column Names
    // printf("Avoided row of column names\n");
    
    int source, destination, tag;
    double timestamp;
    while (fgets(line, sizeof(line), file)) {
        if (count >= capacity) {
            // printf("Increasing capacity for messages array\n");
            capacity *= 2;
            Message* temp = (Message*) realloc(messages, sizeof(Message) * capacity);
            if (temp == NULL) {
                free(messages);
                fclose(file);
                return NULL;
            }
            messages = temp;
        }

        if (sscanf(line, dataFormat, &source, &destination, &tag, &timestamp) == 4) {
            init_message(&messages[count], source, destination, tag, timestamp);
            count++;
        }
    }

    qsort(messages, count, sizeof(Message), MessageTimestampComparator);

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
                /* free any per-receive Fenwick trees before freeing the array */
                for (size_t j = 0; j < count; j++) booking_free(&receives[j]);
                free(receives);
                fclose(file);
                return NULL;
            }
            receives = temp;
        }

        if (sscanf(line, dataFormat, &source, &rank, &tag, &timestamp) == 4) {
            init_receive(&receives[count], rank, source, tag, timestamp);
            count++;
        }
    }

    qsort(receives, count, sizeof(Receive), ReceiveTimestampComparator);

    fclose(file);
    *receiveCount = count;
    return receives;
}

int* GetRanks(Message *messages, int messageCount, Receive *receives, int receiveCount, int *rankCount) {
    int capacity = INITIAL_READ_CAPACITY, count = 0;
    int *processRanks = (int*) calloc(capacity, sizeof(int));

    for (int i = 0; i < messageCount; i++) {
        if (!Contains(messages[i].destination, processRanks, count, NULL)) {
            processRanks[count] = messages[i].destination;
            count++;

            if (count >= capacity) {
                capacity *= 2;
                int *temp = (int*) realloc(processRanks, sizeof(int) * capacity);
                if (temp == NULL) {
                    free(processRanks);
                    return NULL;
                }
                processRanks = temp;
            }
        }
        
        if (!Contains(messages[i].source, processRanks, count, NULL)) {
            processRanks[count] = messages[i].source;
            count++;
            
            if (count >= capacity) {
                capacity *= 2;
                int *temp = (int*) realloc(processRanks, sizeof(int) * capacity);
                if (temp == NULL) {
                    free(processRanks);
                    return NULL;
                }
                processRanks = temp;
            }
        }

    }

    for (int i = 0; i < receiveCount; i++) {
        if (!Contains(receives[i].rank, processRanks, count, NULL)) {
            processRanks[count] = receives[i].rank;
            count++;

            if (count >= capacity) {
                capacity *= 2;
                int *temp = (int*) realloc(processRanks, sizeof(int) * capacity);
                if (temp == NULL) {
                    free(processRanks);
                    return NULL;
                }
                processRanks = temp;
            }
        }
        
        if (!Contains(receives[i].source, processRanks, count, NULL)) {
            processRanks[count] = receives[i].source;
            count++;

            if (count >= capacity) {
                capacity *= 2;
                int *temp = (int*) realloc(processRanks, sizeof(int) * capacity);
                if (temp == NULL) {
                    free(processRanks);
                    return NULL;
                }
                processRanks = temp;
            }
        }

    }

    *rankCount = count;
    return processRanks;
}
