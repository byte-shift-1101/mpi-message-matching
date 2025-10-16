CC = gcc
CFLAGS = -Wall -Werror
SRC = src/main.c src/message.c src/receive.c src/read_data.c src/linked_list.c src/hash_implementation.c src/process.c src/thread_pool.c
TARGET = optimized_tag_matching.out

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -f $(TARGET)