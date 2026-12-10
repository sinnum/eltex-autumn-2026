CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
TARGET = taxi
OBJECTS = main.o driver.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

main.o: main.c driver.h protocol.h
	$(CC) $(CFLAGS) -c main.c

driver.o: driver.c driver.h protocol.h
	$(CC) $(CFLAGS) -c driver.c

clean:
	rm -f $(TARGET) $(OBJECTS)

.PHONY: all clean
