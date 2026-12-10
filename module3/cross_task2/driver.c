#define _GNU_SOURCE

#include "driver.h"
#include "protocol.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>

#define MAX_EVENTS 4
#define EVENT_COMMAND 1
#define EVENT_TIMER 2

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

static int timespec_compare(struct timespec a, struct timespec b)
{
    if (a.tv_sec != b.tv_sec)
        return (a.tv_sec > b.tv_sec) ? 1 : -1;
    if (a.tv_nsec != b.tv_nsec)
        return (a.tv_nsec > b.tv_nsec) ? 1 : -1;
    return 0;
}

static uint32_t remaining_seconds(struct timespec deadline)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    if (timespec_compare(now, deadline) >= 0)
        return 0;

    time_t seconds = deadline.tv_sec - now.tv_sec;
    long nanoseconds = deadline.tv_nsec - now.tv_nsec;
    if (nanoseconds < 0) {
        --seconds;
        nanoseconds += 1000000000L;
    }
    if (nanoseconds > 0)
        ++seconds; 

    if (seconds < 0)
        return 0;
    if ((uint64_t)seconds > UINT32_MAX)
        return UINT32_MAX;
    return (uint32_t)seconds;
}

static void send_response(int fd, int32_t code, uint32_t remaining,
                          const char *message)
{
    response_t response;
    memset(&response, 0, sizeof(response));
    response.code = code;
    response.remaining_seconds = remaining;
    snprintf(response.text, sizeof(response.text), "%s", message);
    (void)write_all(fd, &response, sizeof(response));
}

int driver_process(int command_fd, int response_fd)
{
    int epoll_fd = -1;
    int timer_fd = -1;
    int busy = 0;
    struct timespec deadline = {0, 0};

    timer_fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    if (timer_fd < 0)
        goto fail;

    epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (epoll_fd < 0)
        goto fail;

    struct epoll_event event;
    memset(&event, 0, sizeof(event));
    event.events = EPOLLIN | EPOLLHUP | EPOLLERR;
    event.data.u32 = EVENT_COMMAND;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, command_fd, &event) < 0)
        goto fail;

    memset(&event, 0, sizeof(event));
    event.events = EPOLLIN;
    event.data.u32 = EVENT_TIMER;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, timer_fd, &event) < 0)
        goto fail;

    for (;;) {
        struct epoll_event events[MAX_EVENTS];
        int count = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            break;
        }

        for (int i = 0; i < count; ++i) {
            if (events[i].data.u32 == EVENT_TIMER) {
                uint64_t expirations;
                (void)read(timer_fd, &expirations, sizeof(expirations));
                busy = 0;
            }
        }

        for (int i = 0; i < count; ++i) {
            if (events[i].data.u32 != EVENT_COMMAND)
                continue;

            if (events[i].events & (EPOLLHUP | EPOLLERR))
                goto done;

            command_t command;
            int read_result = read_all(command_fd, &command, sizeof(command));
            if (read_result <= 0)
                goto done;

            if (command.type == CMD_SHUTDOWN)
                goto done;

            if (busy && remaining_seconds(deadline) == 0)
                busy = 0;

            if (command.type == CMD_GET_STATUS) {
                if (busy) {
                    uint32_t left = remaining_seconds(deadline);
                    char message[RESPONSE_TEXT_SIZE];
                    snprintf(message, sizeof(message), "Busy %u", left);
                    send_response(response_fd, RESP_BUSY, left, message);
                } else {
                    send_response(response_fd, RESP_OK, 0, "Available");
                }
                continue;
            }

            if (command.type == CMD_SEND_TASK) {
                if (command.task_seconds == 0 ||
                    command.task_seconds > MAX_TASK_SECONDS) {
                    send_response(response_fd, RESP_ERROR, 0,
                                  "Invalid task_timer");
                    continue;
                }

                if (busy) {
                    uint32_t left = remaining_seconds(deadline);
                    char message[RESPONSE_TEXT_SIZE];
                    snprintf(message, sizeof(message), "Busy %u", left);
                    send_response(response_fd, RESP_BUSY, left, message);
                    continue;
                }

                struct itimerspec timer;
                memset(&timer, 0, sizeof(timer));
                timer.it_value.tv_sec = command.task_seconds;
                if (timerfd_settime(timer_fd, 0, &timer, NULL) < 0) {
                    send_response(response_fd, RESP_ERROR, 0,
                                  "Could not start timer");
                    continue;
                }

                clock_gettime(CLOCK_MONOTONIC, &deadline);
                deadline.tv_sec += command.task_seconds;
                busy = 1;
                send_response(response_fd, RESP_OK, command.task_seconds,
                              "Task accepted; Busy");
                continue;
            }

            send_response(response_fd, RESP_ERROR, 0, "Unknown command");
        }
    }

done:
    if (epoll_fd >= 0)
        close(epoll_fd);
    if (timer_fd >= 0)
        close(timer_fd);
    close(command_fd);
    close(response_fd);
    return 0;

fail:
    if (epoll_fd >= 0)
        close(epoll_fd);
    if (timer_fd >= 0)
        close(timer_fd);
    close(command_fd);
    close(response_fd);
    return 1;
}
