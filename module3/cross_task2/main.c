#define _POSIX_C_SOURCE 200809L

#include "driver.h"
#include "protocol.h"

#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_DRIVERS 128
#define INPUT_SIZE 256

typedef struct {
    pid_t pid;
    int command_fd;
    int response_fd;
} driver_info_t;

static driver_info_t drivers[MAX_DRIVERS];
static size_t driver_count = 0;

static int write_all(int fd, const void *buffer, size_t size)
{
    const char *p = buffer;
    size_t written = 0;
    while (written < size) {
        ssize_t n = write(fd, p + written, size - written);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return -1;
        written += (size_t)n;
    }
    return 0;
}

static int read_all(int fd, void *buffer, size_t size)
{
    char *p = buffer;
    size_t received = 0;
    while (received < size) {
        ssize_t n = read(fd, p + received, size - received);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            return 0;
        received += (size_t)n;
    }
    return 1;
}

static driver_info_t *find_driver(pid_t pid)
{
    for (size_t i = 0; i < driver_count; ++i) {
        if (drivers[i].pid == pid)
            return &drivers[i];
    }
    return NULL;
}

static int request_driver(driver_info_t *driver, uint32_t type,
                          uint32_t seconds, response_t *response)
{
    command_t command = { .type = type, .task_seconds = seconds };
    if (write_all(driver->command_fd, &command, sizeof(command)) < 0)
        return -1;
    int result = read_all(driver->response_fd, response, sizeof(*response));
    return result == 1 ? 0 : -1;
}

static void create_driver(void)
{
    if (driver_count >= MAX_DRIVERS) {
        printf("Достигнут лимит водителей (%d)\n", MAX_DRIVERS);
        return;
    }

    int command_pipe[2];
    int response_pipe[2];
    if (pipe(command_pipe) < 0 || pipe(response_pipe) < 0) {
        perror("pipe");
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        close(command_pipe[0]); close(command_pipe[1]);
        close(response_pipe[0]); close(response_pipe[1]);
        return;
    }

    if (pid == 0) {
        close(command_pipe[1]);
        close(response_pipe[0]);
        for (size_t i = 0; i < driver_count; ++i) {
            close(drivers[i].command_fd);
            close(drivers[i].response_fd);
        }
        int result = driver_process(command_pipe[0], response_pipe[1]);
        _exit(result == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    }

    close(command_pipe[0]);
    close(response_pipe[1]);
    drivers[driver_count].pid = pid;
    drivers[driver_count].command_fd = command_pipe[1];
    drivers[driver_count].response_fd = response_pipe[0];
    ++driver_count;

    printf("Создан водитель. PID: %ld\n", (long)pid);
}

static int parse_positive_number(const char *text, unsigned long *value)
{
    char *end = NULL;
    errno = 0;
    unsigned long parsed = strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed == 0)
        return -1;
    *value = parsed;
    return 0;
}

static void send_task_command(char *pid_text, char *time_text)
{
    unsigned long pid_value, seconds;
    if (parse_positive_number(pid_text, &pid_value) < 0 ||
        parse_positive_number(time_text, &seconds) < 0 ||
        pid_value > (unsigned long)INT32_MAX ||
        seconds > MAX_TASK_SECONDS) {
        printf("Использование: send_task <pid> <task_timer> (1..%d секунд)\n",
               MAX_TASK_SECONDS);
        return;
    }

    driver_info_t *driver = find_driver((pid_t)pid_value);
    if (!driver) {
        printf("Водитель с PID %lu не найден в этом экземпляре CLI\n", pid_value);
        return;
    }

    response_t response;
    if (request_driver(driver, CMD_SEND_TASK, (uint32_t)seconds, &response) < 0) {
        printf("Не удалось получить ответ от водителя %ld\n", (long)driver->pid);
        return;
    }
    printf("Driver %ld: %s\n", (long)driver->pid, response.text);
}

static void get_status_command(char *pid_text)
{
    unsigned long pid_value;
    if (parse_positive_number(pid_text, &pid_value) < 0 ||
        pid_value > (unsigned long)INT32_MAX) {
        printf("Использование: get_status <pid>\n");
        return;
    }

    driver_info_t *driver = find_driver((pid_t)pid_value);
    if (!driver) {
        printf("Водитель с PID %lu не найден в этом экземпляре CLI\n", pid_value);
        return;
    }

    response_t response;
    if (request_driver(driver, CMD_GET_STATUS, 0, &response) < 0) {
        printf("Не удалось получить ответ от водителя %ld\n", (long)driver->pid);
        return;
    }
    printf("Driver %ld: %s\n", (long)driver->pid, response.text);
}

static void get_drivers(void)
{
    if (driver_count == 0) {
        printf("Водителей пока нет\n");
        return;
    }

    for (size_t i = 0; i < driver_count; ++i) {
        response_t response;
        if (request_driver(&drivers[i], CMD_GET_STATUS, 0, &response) < 0) {
            printf("PID %ld: нет ответа (возможно, процесс завершился)\n",
                   (long)drivers[i].pid);
        } else {
            printf("PID %ld: %s\n", (long)drivers[i].pid, response.text);
        }
    }
}

static void shutdown_drivers(void)
{
    for (size_t i = 0; i < driver_count; ++i) {
        command_t command = { .type = CMD_SHUTDOWN, .task_seconds = 0 };
        (void)write_all(drivers[i].command_fd, &command, sizeof(command));
        close(drivers[i].command_fd);
        close(drivers[i].response_fd);
    }

    for (size_t i = 0; i < driver_count; ++i) {
        int status;
        while (waitpid(drivers[i].pid, &status, 0) < 0 && errno == EINTR)
            ;
    }
    driver_count = 0;
}

static void print_help(void)
{
    puts("Команды:");
    puts("  create_driver             создать водителя");
    puts("  send_task <pid> <seconds> назначить задание на указанное время");
    puts("  get_status <pid>          узнать состояние водителя");
    puts("  get_drivers               показать всех водителей");
    puts("  help                      показать справку");
    puts("  exit                      завершить диспетчер и всех водителей");
}

int main(void)
{
    /* A dead child must not terminate the dispatcher with SIGPIPE. */
    signal(SIGPIPE, SIG_IGN);

    char line[INPUT_SIZE];
    puts("Такси-диспетчер запущен. Введите help для списка команд.");

    for (;;) {
        printf("taxi> ");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin)) {
            if (feof(stdin))
                break;
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            perror("fgets");
            break;
        }

        char *saveptr = NULL;
        char *command = strtok_r(line, " \t\r\n", &saveptr);
        if (!command)
            continue;

        if (strcmp(command, "create_driver") == 0) {
            create_driver();
        } else if (strcmp(command, "send_task") == 0) {
            char *pid_text = strtok_r(NULL, " \t\r\n", &saveptr);
            char *time_text = strtok_r(NULL, " \t\r\n", &saveptr);
            char *extra = strtok_r(NULL, " \t\r\n", &saveptr);
            if (!pid_text || !time_text || extra)
                puts("Использование: send_task <pid> <task_timer>");
            else
                send_task_command(pid_text, time_text);
        } else if (strcmp(command, "get_status") == 0) {
            char *pid_text = strtok_r(NULL, " \t\r\n", &saveptr);
            char *extra = strtok_r(NULL, " \t\r\n", &saveptr);
            if (!pid_text || extra)
                puts("Использование: get_status <pid>");
            else
                get_status_command(pid_text);
        } else if (strcmp(command, "get_drivers") == 0) {
            get_drivers();
        } else if (strcmp(command, "help") == 0) {
            print_help();
        } else if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) {
            break;
        } else {
            puts("Неизвестная команда. Введите help.");
        }
    }

    puts("Завершение работы диспетчера...");
    shutdown_drivers();
    return EXIT_SUCCESS;
}
