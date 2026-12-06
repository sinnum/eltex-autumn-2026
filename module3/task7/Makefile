CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
LDLIBS  = -pthread

all: server client

server: server.c protocol.h
	$(CC) $(CFLAGS) server.c -o server $(LDLIBS)

client: client.c protocol.h
	$(CC) $(CFLAGS) client.c -o client $(LDLIBS)

clean:
	rm -f server client

.PHONY: all clean