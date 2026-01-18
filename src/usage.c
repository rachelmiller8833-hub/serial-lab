#include <stdio.h>
#include "usage.h"

void print_general_help(FILE *out)
{
    fprintf(out,
        "Serial Lab - CLI tool for serial communication\n\n"
        "Usage:\n"
        "  serial_lab <command> [options]\n\n"
        "Commands:\n"
        "  send     Send data to device\n"
        "  expect   Wait for data from device\n\n"
        "Run 'serial_lab <command> --help' for command-specific help.\n"
    );
}

void print_send_help(FILE *out)
{
    fprintf(out,
        "Usage:\n"
        "  serial_lab send --port <path> --data <string> [--timeout <ms>]\n\n"
        "Required:\n"
        "  --port <path>       Serial port path\n"
        "  --data <string>     Data to send\n\n"
        "Optional:\n"
        "  --eol <type>        Line ending: lf | crlf | none (default: none)\n"
        "  --timeout <ms>      Timeout in milliseconds\n"
    );
}

void print_expect_help(FILE *out)
{
    fprintf(out,
        "Usage:\n"
        "  serial_lab expect --port <path> --match <string> [--timeout <ms>]\n\n"
        "Required:\n"
        "  --port <path>       Serial port path\n"
        "  --match <string>    Expected data\n\n"
        "Optional:\n"
        "  --timeout <ms>      Timeout in milliseconds\n"
    );
}
