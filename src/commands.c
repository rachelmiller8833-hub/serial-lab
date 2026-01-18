#include <stdio.h>    // fprintf
#include <errno.h>    // errno
#include <fcntl.h>    // open
#include <string.h>   // memset, strlen
#include <unistd.h>   // close, write

#include "cli_parse.h"
#include "commands.h"
#include "usage.h"
#include "serial_lab.h"

static const char *eol_bytes(sl_eol_t eol)
{
    switch (eol) {
        case SL_EOL_LF:   return "\n";
        case SL_EOL_CRLF: return "\r\n";
        case SL_EOL_NONE: return "";
        default:          return "";
    }
}

static size_t eol_len(sl_eol_t eol)
{
    switch (eol) {
        case SL_EOL_LF:   return 1;
        case SL_EOL_CRLF: return 2;
        case SL_EOL_NONE: return 0;
        default:          return 0;
    }
}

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

static int write_all_or_fail(int fd, const void *buf, size_t len, const char *what)
{
    if (len == 0) return SL_EXIT_OK;

    const ssize_t n = write(fd, buf, len);
    if (n < 0) {
        fprintf(stderr, "serial_lab: write(%s) failed: %s\n", what, strerror(errno));
        return SL_ERR_IO;
    }
    if ((size_t)n != len) {
        fprintf(stderr, "serial_lab: write(%s) partial: wrote %zd of %zu bytes\n", what, n, len);
        return SL_ERR_IO;
    }

    return SL_EXIT_OK;
}

static int close_fd_or_fail(int *pfd)
{
    if (pfd == NULL || *pfd < 0) {
        return SL_EXIT_OK;
    }

    if (close(*pfd) != 0) {
        fprintf(stderr, "serial_lab: close() failed: %s\n", strerror(errno));
        return SL_ERR_IO;
    }

    *pfd = -1;
    return SL_EXIT_OK;
}

int sl_cmd_send(const send_args_t *args)
{
    int rc = SL_EXIT_OK;
    int fd = -1;
    
    fd = open(args->port, O_WRONLY | O_NOCTTY);
    if (fd < 0) {
        fprintf(stderr, "serial_lab: open('%s') failed: %s\n",
                args->port, strerror(errno));
        rc = SL_ERR_IO;
        goto cleanup;
    }

    /* write data */
    {
        rc = write_all_or_fail(fd, args->data, strlen(args->data), "data");
        if (rc != SL_EXIT_OK) {
            goto cleanup;
        }
    }

    /* write EOL (optional) */
    {
        const char *e = eol_bytes(args->eol);
        const size_t elen = eol_len(args->eol);

        if (elen > 0) {
            int rc = write_all_or_fail(fd, e, elen, "eol");
            if (rc != SL_EXIT_OK) {
                goto cleanup;
            }
        }
    }

    cleanup:
    {
        int close_rc = close_fd_or_fail(&fd);
        if (close_rc != SL_EXIT_OK) {
            return close_rc;
        }
    }
    return rc;
}

int handle_send(int argc, char **argv) 
{
    send_args_t args;
    memset(&args, 0, sizeof(args));

    /* defaults */
    args.eol = SL_EOL_NONE;
    args.timeout_ms = -1;
    const char *eol_str = NULL;

    opt_spec_t specs[] = {
        { "--port",    1, OPT_STRING,       &args.port },
        { "--data",    1, OPT_STRING,       &args.data },
        { "--eol",     1, OPT_STRING,       &eol_str   },   /* parse as string */
        { "--timeout", 0, OPT_INT_POSITIVE, &args.timeout_ms }
    };

    char errbuf[128];
    parse_result_t r = parse_command_args(
        "send", 
        argc, 
        argv,
        specs, 
        (int)(sizeof(specs)/sizeof(specs[0])), 
        errbuf, 
        sizeof(errbuf)
    );
    

    if(r == PARSE_HELP){
        print_send_help(stdout);
        return SL_EXIT_OK;
    }

    if (r == PARSE_ERR) {
        return usage_error(HELP_SEND, errbuf);
    }

    if (eol_str != NULL) {
        if (strcmp(eol_str, "none") == 0) args.eol = SL_EOL_NONE;
        else if (strcmp(eol_str, "lf") == 0) args.eol = SL_EOL_LF;
        else if (strcmp(eol_str, "crlf") == 0) args.eol = SL_EOL_CRLF;
        else return usage_error(HELP_SEND, "--eol must be one of: none|lf|crlf");
    }

    return sl_cmd_send(&args);
}

int handle_expect(int argc, char **argv)
{
    expect_args_t args;
    memset(&args, 0, sizeof(args));

    args.timeout_ms = -1;

    opt_spec_t specs[] = {
        { "--port",    1, OPT_STRING,       &args.port },
        { "--match",   1, OPT_STRING,       &args.match },
        { "--timeout", 0, OPT_INT_POSITIVE, &args.timeout_ms }
    };

    char errbuf[128];
    parse_result_t r = parse_command_args(
        "expect", 
        argc, 
        argv, 
        specs, 
        (int)(sizeof(specs)/sizeof(specs[0])), 
        errbuf,
        sizeof(errbuf)
    );
    
    if (r == PARSE_HELP) {
        print_expect_help(stdout);
        return SL_EXIT_OK;
    }

    if (r == PARSE_ERR) {
        return usage_error(HELP_EXPECT, errbuf);
    }        

    /* Phase 2: expect is intentionally not implemented yet */
    fprintf(stderr, "serial_lab: expect is not implemented yet (coming in Phase 3)\n");
    return SL_EXIT_INTERNAL_ERROR;
}