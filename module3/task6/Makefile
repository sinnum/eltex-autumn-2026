
CC = gcc

CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
LDFLAGS = -pthread

TARGET = udpchat

OBJ = main.o chat.o network.o

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

main.o: main.c chat.h network.h
	$(CC) $(CFLAGS) -c main.c -o main.o

chat.o: chat.c chat.h network.h
	$(CC) $(CFLAGS) -c chat.c -o chat.o

network.o: network.c network.h
	$(CC) $(CFLAGS) -c network.c -o network.o

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean

