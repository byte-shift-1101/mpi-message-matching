#include "../include/utils.h"
#include "../include/components.h"

Message* GetMessages(int *messageCount);
Receive* GetReceives(int *receiveCount);

int main() {
    int messageCount, receiveCount;
    Message *messages = GetMessages(&messageCount);
    printf("Read %d messages\n", messageCount);
    Receive *receives = GetReceives(&receiveCount);
    printf("Read %d receives\n", receiveCount);

    free(messages);
    free(receives);

    return 0;
}