#include <stdio.h>
#include <string.h>

#include "serial_lab.h"

static void print_help(FILE *out)
{
    fprintf(out,
            "Serial Lab – Serial communication CLI tool\n"
            "\n"
            "Usage:\n"
            "  serial_lab [options]\n"
            "\n"
            "Options:\n"
            "  -h, --help    Show this help message\n");
}

int main(int argc, char **argv)
{
    /* No arguments: show help (Phase 0 UX choice) */
    if (argc == 1) {
        print_help(stdout);
        return SL_EXIT_OK;
    }

    /* Help flags */
    if (argc == 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        print_help(stdout);
        return SL_EXIT_OK;
    }

    /* Unknown arguments */
    fprintf(stderr, "Error: unknown argument '%s'\n", argv[1]);
    fprintf(stderr, "Try: serial_lab --help\n");
    return SL_EXIT_INVALID_ARGS;
}
