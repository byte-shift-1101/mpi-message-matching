#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define HASH_TABLE_SIZE 1024
#define THREAD_COUNT 4

Message* GetMessages(int *messageCount);
Receive* GetReceives(int *receiveCount);

#endif