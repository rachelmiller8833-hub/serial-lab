#include <stdio.h>

#include "cli_parse.h"
#include "commands.h"
#include "usage.h"
#include "serial_lab.h"


int usage_error(help_kind_t kind, const char *msg)
{
    fprintf(stderr, "Error: %s\n\n", msg);

    switch (kind) {
        case HELP_SEND:
            print_send_help(stderr);
            break;
        case HELP_EXPECT:
            print_expect_help(stderr);
            break;
        case HELP_GENERAL:
            print_general_help(stderr);
            break;
    }
    return SL_EXIT_INVALID_ARGS;
}

typedef struct {
    const char *port;
    const char *data;
    int timeout_ms;
} send_args_t;

typedef struct {
    const char *port;
    const char *match;
    int timeout_ms; /* -1 means not provided */
} expect_args_t;

int handle_send(int argc, char **argv) 
{
    char err[256];
    send_args_t args;
    args.port = NULL;
    args.data = NULL;
    args.timeout_ms = -1;

    opt_spec_t send_specs[] = {
        { "--port",    1, OPT_STRING,       &args.port },
        { "--data",    1, OPT_STRING,       &args.data },
        { "--timeout", 0, OPT_INT_POSITIVE, &args.timeout_ms }
    };

    parse_result_t r = parse_command_args("send", argc, argv,
                                            send_specs, (int)(sizeof(send_specs)/sizeof(send_specs[0])),
                                            err, sizeof(err)
                                        );
    

    if(r == PARSE_HELP){
        print_send_help(stdout);
        return SL_EXIT_OK;
    }

    if (r == PARSE_ERR) {
        return usage_error(HELP_SEND, (err[0] != '\0') ? err : "invalid arguments");
    }       

    /* Phase 1: parsing/validation only */
    printf("send: parsed OK (not implemented)\n");
    printf(" port: %s\n", args.port);
    printf(" data: %s\n", args.data);
    if (args.timeout_ms > 0) {
        printf(" timeout_ms: %d\n", args.timeout_ms);
    }
    return SL_EXIT_OK;
}

int handle_expect(int argc, char **argv)
{
    char err[256];
    expect_args_t args;
    args.port = NULL;
    args.match = NULL;
    args.timeout_ms = -1;

    opt_spec_t expect_specs[] = {
        { "--port",    1, OPT_STRING,       &args.port },
        { "--match",   1, OPT_STRING,       &args.match },
        { "--timeout", 0, OPT_INT_POSITIVE, &args.timeout_ms }
    };

    parse_result_t r = parse_command_args("expect", argc, argv, 
        expect_specs, (int)(sizeof(expect_specs)/sizeof(expect_specs[0])), 
        err, sizeof(err)
    );
    
    if (r == PARSE_HELP) {
        print_expect_help(stdout);
        return SL_EXIT_OK;
    }

    if (r == PARSE_ERR) {
        return usage_error(HELP_EXPECT, (err[0] != '\0') ? err : "invalid arguments");
    }        

    /* Phase 1: parsing/validation only */
    printf("expect: parsed OK (not implemented)\n");
    printf("  port: %s\n", args.port);
    printf("  match: %s\n", args.match);
    if (args.timeout_ms > 0) {
        printf("  timeout_ms: %d\n", args.timeout_ms);
    }
    return SL_EXIT_OK;
}