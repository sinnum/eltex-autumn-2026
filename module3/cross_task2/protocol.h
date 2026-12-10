#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define MAX_TASK_SECONDS 86400
#define RESPONSE_TEXT_SIZE 128

typedef enum {
    CMD_SEND_TASK = 1,
    CMD_GET_STATUS = 2,
    CMD_SHUTDOWN = 3
} command_type_t;

typedef struct {
    uint32_t type;
    uint32_t task_seconds;
} command_t;

typedef struct {
    int32_t code;
    uint32_t remaining_seconds;
    char text[RESPONSE_TEXT_SIZE];
} response_t;

enum {
    RESP_OK = 0,
    RESP_BUSY = 1,
    RESP_ERROR = 2
};

#endif
