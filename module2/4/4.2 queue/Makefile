CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -g
TARGET  = queue_app
OBJS    = main.o queue.o

# Цель по умолчанию
all: $(TARGET)

# Линковка объектных файлов в исполняемый файл
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Шаблонное правило для сборки всех .o файлов.
# Зависит от соответствующего .c файла и от queue.h (если заголовок изменится — пересоберется всё)
%.o: %.c queue.h
	$(CC) $(CFLAGS) -c $< -o $@

# Очистка проекта
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
