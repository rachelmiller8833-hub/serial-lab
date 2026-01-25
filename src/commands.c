#include <errno.h>
#include <stdio.h>    // fprintf
#include <errno.h>    // errno
#include <fcntl.h>    // open
#include <string.h>   // memset, strlen
#include <unistd.h>   // close, write
#include <poll.h>     // poll 
#include <time.h>     // clock_gettime
#include <stdlib.h>   // malloc, free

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

static long long now_ms_monotonic(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

static int buf_contains(const char *buf, size_t len, const char *needle)
{
    size_t nlen = strlen(needle);
    if (nlen == 0) return 1;      /* empty match -> immediate success */
    if (len < nlen) return 0;

    /* naive substring scan (good enough for Phase 3) */
    for (size_t i = 0; i + nlen <= len; i++) {
        if (memcmp(buf + i, needle, nlen) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Since we're reading chunk by chunk, we don't want to loose data,
   func appends `src` to rolling buffer `dst` of capacity `cap`.
   Keeps only the last `cap` bytes. Updates *dst_len. */
static void buf_append_rolling(char *dst, size_t cap, size_t *dst_len,
                                const char *src, size_t src_len)
{
    if (cap == 0) return;

    if (src_len >= cap) {
        /* keep last cap bytes of src */
        memcpy(dst, src + (src_len - cap), cap);
        *dst_len = cap;
        return;
    }

    if (*dst_len + src_len <= cap) {
        memcpy(dst + *dst_len, src, src_len);
        *dst_len += src_len;
        return;
    }

    /* need to roll */
    size_t overflow = (*dst_len + src_len) - cap;
    memmove(dst, dst + overflow,*dst_len - overflow);
    memcpy(dst + (*dst_len - overflow), src, src_len);
    *dst_len = cap;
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

int sl_cmd_expect(const expect_args_t *args)
{
    int rc = SL_EXIT_OK;
    int fd = -1;

    /* Rolling buffer: keep enough to catch match across reads */
    const size_t match_len = strlen(args->match);
    const size_t chunk_max = 256; /* must match tmp[] size below */
    size_t cap = 256;
    
    if (match_len > 0) {
        size_t needed = match_len + (chunk_max - 1);
        if (needed > cap) cap = needed;
    }

    char *buf = NULL;
    size_t buf_len = 0;

    long long deadline_ms = -1;

    fd = open(args->port, O_RDONLY | O_NOCTTY);
    if (fd < 0) {
        fprintf(stderr, "serial_lab: open('%s') failed: %s\n",
                args->port, strerror(errno));
        rc = SL_ERR_IO;
        goto cleanup;
    }

    buf = malloc(cap);
    if (!buf) {
        fprintf(stderr, "serial_lab: malloc() failed\n");
        rc = SL_EXIT_INTERNAL_ERROR;
        goto cleanup;
    }

    /* Timeout policy for Phase 3:
       - if args->timeout_ms == -1 => wait forever
       - else => timeout after that many ms
    */
    if (args->timeout_ms != -1) {
        long long now = now_ms_monotonic();
        if (now < 0) {
            fprintf(stderr, "serial_lab: clock_gettime() failed\n");
            rc = SL_EXIT_INTERNAL_ERROR;
            goto cleanup;
        }
        deadline_ms = now + (long long)args->timeout_ms;
    }

    /* Quick win: empty match means success immediately */
    if (match_len == 0) {
        rc = SL_EXIT_OK;
        goto cleanup;
    }

    for (;;) {
        int poll_timeout = -1; /* infinite by default */
        if (deadline_ms != -1) {
            long long now = now_ms_monotonic();
            if (now < 0) {
                fprintf(stderr, "serial_lab: clock_gettime() failed\n");
                rc = SL_EXIT_INTERNAL_ERROR;
                goto cleanup;
            }
            long long remaining = deadline_ms - now;
            if (remaining <= 0) {
                fprintf(stderr, "serial_lab: expect timed out after %d ms\n", args->timeout_ms);
                rc = SL_EXIT_TIMEOUT;
                goto cleanup;
            }
            if (remaining > 2147483647LL) remaining = 2147483647LL;
            poll_timeout = (int)remaining;
        }

        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;

        int pr = poll(&pfd, 1, poll_timeout);
        if (pr < 0) {
            if (errno == EINTR) continue; /* signal has come in the middle of polling, it returned with EINTR */
            fprintf(stderr, "serial_lab: poll() failed: %s\n", strerror(errno));
            rc = SL_ERR_IO;
            goto cleanup;
        }
        if (pr == 0) {
            fprintf(stderr, "serial_lab: expect timed out after %d ms\n", args->timeout_ms);
            rc = SL_EXIT_TIMEOUT;
            goto cleanup;
        }

        if (pfd.revents & POLLIN) {
            char tmp[256];
            ssize_t n = read(fd, tmp, sizeof(tmp));
            if (n < 0) {
                if (errno == EINTR) continue;
                fprintf(stderr, "serial_lab: read() failed %s\n", strerror(errno));
                rc = SL_ERR_IO;
                goto cleanup;
            }
            if (n == 0) {
                 /* EOF / hangup: treat as "no more data" => if timeout exists, keep waiting until timeout;
                   if no timeout, this would spin. So handle as timeout-like / IO-like?
                   For Phase 3, treat EOF as IO error to avoid infinite loop on PTY close.
                */
                fprintf(stderr, "serial_lab: read() got EOF\n");
                rc = SL_ERR_IO;
                goto cleanup;
            }

            buf_append_rolling(buf, cap, &buf_len, tmp, (size_t)n);

            if (buf_contains(buf, buf_len, args->match)) {
                rc = SL_EXIT_OK;
                goto cleanup;
            }

            continue;
        }

        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "serial_lab: poll() revents=%d\n", (int)pfd.revents);
            rc = SL_ERR_IO;
            goto cleanup;
        }
    }    

cleanup:
    if (buf) free(buf);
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

    return sl_cmd_expect(&args);
}