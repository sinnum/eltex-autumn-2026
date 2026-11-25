CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
TARGET  = phonebook
OBJS    = main.o phonebook.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

main.o: main.c phonebook.h
	$(CC) $(CFLAGS) -c main.c -o main.o

phonebook.o: phonebook.c phonebook.h
	$(CC) $(CFLAGS) -c phonebook.c -o phonebook.o

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean