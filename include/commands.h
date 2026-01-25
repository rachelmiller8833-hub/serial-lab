#ifndef SERIAL_LAB_COMMANDS_H
#define SERIAL_LAB_COMMANDS_H

#include <stddef.h> //size_t

typedef enum {
    SL_EOL_NONE = 0,
    SL_EOL_LF,
    SL_EOL_CRLF
} sl_eol_t;

typedef struct {
    const char *port;
    const char *data;
    sl_eol_t eol;
    int timeout_ms;
} send_args_t;

typedef struct {
    const char *port;
    const char *match;
    int timeout_ms; /* -1 means not provided */
} expect_args_t;

typedef enum {
    HELP_GENERAL = 0,
    HELP_SEND,
    HELP_EXPECT
} help_kind_t;

int usage_error(help_kind_t kind, const char *msg);
int handle_send(int argc, char **argv);
int handle_expect(int argc, char **argv);
int sl_cmd_send(const send_args_t *args);
int sl_cmd_expect(const expect_args_t *args);

#endif