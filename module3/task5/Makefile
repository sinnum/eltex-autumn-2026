CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
LDLIBS  = -lrt -pthread
TARGET  = pc_app
OBJS    = main.o shm_sync.o producer.o consumer.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

%.o: %.c shm_sync.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

# Очистка разделяемой памяти и семафоров POSIX (если программа упала)
clean-ipc:
	rm -f /dev/shm/shm_prod_cons
	rm -f /dev/shm/sem.sem_mutex
	rm -f /dev/shm/sem.sem_empty
	rm -f /dev/shm/sem.sem_full

.PHONY: all clean clean-ipc