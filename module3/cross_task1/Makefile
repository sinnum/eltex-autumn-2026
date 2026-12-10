CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
COMMON = common/raw_udp.c

.PHONY: all clean

all: server_app client_app

server_app: server/server.c server/clients.c server/clients.h $(COMMON) common/raw_udp.h common/protocol.h
	$(CC) $(CFLAGS) -o server_app server/server.c server/clients.c $(COMMON)

client_app: client/client.c $(COMMON) common/raw_udp.h common/protocol.h
	$(CC) $(CFLAGS) -o client_app client/client.c $(COMMON)

clean:
	rm -f server_app client_app
