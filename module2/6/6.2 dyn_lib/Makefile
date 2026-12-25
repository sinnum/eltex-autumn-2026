CC       = gcc
CFLAGS   = -Wall -Wextra -std=c11 -g
LIBFLAGS = $(CFLAGS) -fPIC
TARGET   = phonebook
LIB      = libphonebook.so
MAIN_OBJ = main.o
LIB_OBJS = phonebook.o

all: $(TARGET)

# 1) динамическая библиотека: объекты с -fPIC, линкуем с -shared
$(LIB): $(LIB_OBJS)
	$(CC) $(LIBFLAGS) -shared -o $@ $^

# 2) линкуем main.o с .so; rpath = $ORIGIN, чтобы искать .so рядом с бинарником
$(TARGET): $(MAIN_OBJ) $(LIB)
	$(CC) $(CFLAGS) -o $@ $(MAIN_OBJ) -L. -lphonebook -Wl,-rpath,'$$ORIGIN'

main.o: main.c phonebook.h
	$(CC) $(CFLAGS) -c main.c -o main.o

phonebook.o: phonebook.c phonebook.h
	$(CC) $(LIBFLAGS) -c phonebook.c -o phonebook.o

clean:
	rm -f $(MAIN_OBJ) $(LIB_OBJS) $(LIB) $(TARGET)

.PHONY: all clean
