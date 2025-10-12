#include "../include/utils.h"
#include "../include/components.h"

int main() {
    int messageCount, receiveCount;
    Message *messages = GetMessages(&messageCount);
    Receive *receives = GetReceives(&receiveCount);

    


    free(messages);
    free(receives);

    return 0;
}