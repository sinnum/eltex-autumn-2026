CC       = gcc
CFLAGS   = -Wall -Wextra -std=c11 -g
AR       = ar
TARGET   = phonebook
LIB      = libphonebook.a
MAIN_OBJ = main.o
LIB_OBJS = phonebook.o

all: $(TARGET)

# 1) статическая библиотека из объектного файла phonebook.o
$(LIB): $(LIB_OBJS)
	$(AR) rcs $@ $^

# 2) линкуем main.o с библиотекой 
$(TARGET): $(MAIN_OBJ) $(LIB)
	$(CC) $(CFLAGS) -o $@ $(MAIN_OBJ) -L. -lphonebook

main.o: main.c phonebook.h
	$(CC) $(CFLAGS) -c main.c -o main.o

phonebook.o: phonebook.c phonebook.h
	$(CC) $(CFLAGS) -c phonebook.c -o phonebook.o

clean:
	rm -f $(MAIN_OBJ) $(LIB_OBJS) $(LIB) $(TARGET)

.PHONY: all clean
