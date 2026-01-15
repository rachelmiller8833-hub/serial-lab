#ifndef SERIAL_LAB_CLI_PARSE_H
#define SERIAL_LAB_CLI_PARSE_H

#include <stddef.h>

typedef enum {
    PARSE_OK = 0,
    PARSE_HELP = 1,
    PARSE_ERR = 2
} parse_result_t;

typedef enum {
    OPT_STRING,
    OPT_INT_POSITIVE
} opt_type_t;

typedef struct {
    const char *name;   /* e.g. "--port" */
    int required;       /* 1/0 */
    opt_type_t type;    /* string or positive int */
    void *out_ptr;      /* points to destination field */
} opt_spec_t;

/* Generic CLI parser for a command's options (starting at argv[2]) */
parse_result_t parse_command_args(
    const char *cmd_name,
    int argc,
    char **argv,
    const opt_spec_t *specs,
    int spec_count,
    char *errbuf,
    size_t errbuf_sz
);

int is_help_flag(const char *s);

#endif /* SERIAL_LAB_CLI_PARSE_H */
