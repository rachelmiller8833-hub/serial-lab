#ifndef SERIAL_LAB_COMMANDS_H
#define SERIAL_LAB_COMMANDS_H

typedef enum {
    HELP_GENERAL = 0,
    HELP_SEND,
    HELP_EXPECT
} help_kind_t;

int usage_error(help_kind_t kind, const char *msg);
int handle_send(int argc, char **argv);
int handle_expect(int argc, char **argv);

#endif