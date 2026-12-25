CC       = gcc
CFLAGS   = -Wall -Wextra -std=c11 -g
LIBFLAGS = $(CFLAGS) -fPIC -shared
LDLIBS   = -ldl -lm

LIBS_DIR = libs
TARGET   = calc
MAIN_OBJ = main.o

LIBS = $(LIBS_DIR)/libsum.so   \
       $(LIBS_DIR)/libdiff.so  \
       $(LIBS_DIR)/libmult.so  \
       $(LIBS_DIR)/libdiv.so   \
       $(LIBS_DIR)/libsum_n.so

all: $(TARGET) $(LIBS)

$(LIBS_DIR):
	mkdir -p $(LIBS_DIR)

$(LIBS_DIR)/libsum.so:   sum.c   calc.h | $(LIBS_DIR)
	$(CC) $(LIBFLAGS) -o $@ $<
$(LIBS_DIR)/libdiff.so:  diff.c  calc.h | $(LIBS_DIR)
	$(CC) $(LIBFLAGS) -o $@ $<
$(LIBS_DIR)/libmult.so:  mult.c  calc.h | $(LIBS_DIR)
	$(CC) $(LIBFLAGS) -o $@ $<
$(LIBS_DIR)/libdiv.so:   div.c   calc.h | $(LIBS_DIR)
	$(CC) $(LIBFLAGS) -o $@ $< -lm
$(LIBS_DIR)/libsum_n.so: sum_n.c calc.h | $(LIBS_DIR)
	$(CC) $(LIBFLAGS) -o $@ $<

$(TARGET): $(MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

main.o: main.c calc.h
	$(CC) $(CFLAGS) -c main.c -o main.o

clean:
	rm -f $(MAIN_OBJ) $(TARGET)
	rm -rf $(LIBS_DIR)

.PHONY: all clean
