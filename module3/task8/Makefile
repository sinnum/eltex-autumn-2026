
CC = gcc

CFLAGS = -D_DEFAULT_SOURCE -Wall -Wextra -Wpedantic -std=c11 -O2

TARGET = sniffer

OBJ = main.o sniffer.o parser.o filter.o

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET)

main.o: main.c sniffer.h filter.h
	$(CC) $(CFLAGS) -c main.c -o main.o

sniffer.o: sniffer.c sniffer.h parser.h filter.h
	$(CC) $(CFLAGS) -c sniffer.c -o sniffer.o

parser.o: parser.c parser.h
	$(CC) $(CFLAGS) -c parser.c -o parser.o

filter.o: filter.c filter.h parser.h
	$(CC) $(CFLAGS) -c filter.c -o filter.o

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
