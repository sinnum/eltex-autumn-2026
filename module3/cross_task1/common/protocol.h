#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#define APP_MAGIC 0x43525331u /* "CRS1" */
#define APP_TYPE_DATA  1u
#define APP_TYPE_CLOSE 2u
#define APP_TYPE_REPLY 3u

#define APP_MAX_TEXT 1200
#define APP_HEADER_SIZE 5
#define APP_REPLY_HEADER_SIZE 9

#endif
