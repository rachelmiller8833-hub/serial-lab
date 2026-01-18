#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdarg.h>

#include "serial_lab.h"
#include "usage.h"
#include "cli_parse.h"
#include "commands.h"

int main(int argc, char **argv)
{  
    /* No arguments: show help (Phase 0 UX choice) */
    if (argc == 1) {
        print_general_help(stdout);
        return SL_EXIT_OK;
    }

    /* Help flags */
    if (argc == 2 && is_help_flag(argv[1])) {
        print_general_help(stdout);
        return SL_EXIT_OK;
    }

    /* Command routing */
    if (strcmp(argv[1], "send") == 0) {
        return handle_send(argc, argv);
    }

    if (strcmp(argv[1], "expect") == 0) {
        return handle_expect(argc, argv);
    }

    /* Unknown arguments */
    return usage_error(HELP_GENERAL, "unknown command");
}

