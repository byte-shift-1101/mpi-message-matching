#include "../include/utils.h"
#include "../include/components.h"
#include "../include/thread_pool.h"

#define VISUALIZE_DELAY 0

Message* GetMessages(int *messageCount);
Receive* GetReceives(int *receiveCount);
int* GetRanks(Message *messages, int messageCount, Receive *receives, int receiveCount, int *rankCount);
void Delay(double seconds);

int main() {
    int messageCount, receiveCount;
    Message *messages = GetMessages(&messageCount);
    printf("Read %d messages\n", messageCount);
    Receive *receives = GetReceives(&receiveCount);
    printf("Read %d receives\n", receiveCount);

    int processCount;
    int *ranks = GetRanks(messages, messageCount, receives, receiveCount, &processCount);
    Process *processes = (Process*) calloc(processCount, sizeof(Process));
    for (int i = 0; i < processCount; i++) init_process(&processes[i], ranks[i]);
    AssignSequenceIDs(processes, processCount, receives, receiveCount);
    printf("Created %d ranks\n", processCount);

    ThreadPool pool;
    init_thread_pool(&pool, processes, processCount);
    int messageIndex = 0, receiveIndex = 0;
    while (messageIndex < messageCount || receiveIndex < receiveCount) {
        double nextReceive = (receiveIndex != receiveCount) ? receives[receiveIndex].timestamp : __DBL_MAX__;
        double nextMessage = (messageIndex != messageCount) ? messages[messageIndex].timestamp : __DBL_MAX__;
        
        if (nextReceive <= nextMessage) {
            int posterRank = receives[receiveIndex].rank;
            int posterIndex = GetProcessIndexFromRank(posterRank, processes, processCount);
            post_receive(&processes[posterIndex], &receives[receiveIndex], &pool);
            receiveIndex++;
            continue;
        }

        Message *messagesSent[THREAD_COUNT];
        int messageSentCount = 0;
        for (int i = 0; i < THREAD_COUNT; i++) {
            if (messageIndex < messageCount && nextMessage < nextReceive) {
                messagesSent[i] = &messages[messageIndex++];
                messageSentCount++;
                nextMessage = (messageIndex != messageCount) ? messages[messageIndex].timestamp : __DBL_MAX__;
            }
        }
        
        ThreadMessages(&pool, messagesSent, messageSentCount);

        Delay(VISUALIZE_DELAY);
    }

    // for (int i = 0; i < messageCount + receiveCount; i++) {
    //     double nextReceive = (receiveIndex != receiveCount) ? receives[receiveIndex].timestamp : __DBL_MAX__;
    //     double nextMessage = (messageIndex != messageCount) ? messages[messageIndex].timestamp : __DBL_MAX__;

    //     if (nextMessage < nextReceive) {
    //         int destinationRank = messages[messageIndex].destination;
    //         int destinationIndex = GetProcessIndexFromRank(destinationRank, processes, processCount);
    //         send_message(&processes[destinationIndex], &messages[messageIndex]);
    //         messageIndex++;
    //     } else {
    //         int posterRank = receives[receiveIndex].rank;
    //         int posterIndex = GetProcessIndexFromRank(posterRank, processes, processCount);
    //         post_receive(&processes[posterIndex], &receives[receiveIndex]);
    //         receiveIndex++;
    //     }

    //     Delay(0.1);
    // }

    free(messages);
    free(receives);

    return 0;
}