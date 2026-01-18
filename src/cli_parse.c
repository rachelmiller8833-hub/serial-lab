#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <stdarg.h>

#include "cli_parse.h"

int is_help_flag(const char *s)
{
    return (strcmp(s, "-h") == 0 || strcmp(s, "--help") == 0);
}


/* private helpers */
static void set_err(char *buf, size_t sz, const char *fmt, ...)
{
    if (!buf || sz == 0) return;

    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sz, fmt, ap);
    va_end(ap);
}

static const opt_spec_t *find_opt(const opt_spec_t *specs, int count, const char *name)
{
    for (int i = 0; i < count; i++) {
        if (strcmp(specs[i].name, name) == 0) {
            return &specs[i];
        }
    }
    return NULL;
}

static int parse_positive_int(const char *s, int *out)
{
    char *end = NULL;
    long v;

    errno = 0;
    v = strtol(s, &end, 10);

    if (errno != 0) return 0;
    if (end == s || *end != '\0') return 0;
    if (v <= 0 || v > 2147483647L) return 0;

    *out = (int)v;
    return 1;
}

/* public function */
parse_result_t parse_command_args(
    const char *cmd_name,
    int argc,
    char **argv,
    const opt_spec_t *specs,
    int spec_count,
    char *errbuf,
    size_t errbuf_sz
)
{
    if (errbuf && errbuf_sz > 0) {
        errbuf[0] = '\0';
    }

    for (int i = 2; i < argc; i++) {
        if (is_help_flag(argv[i])) {
            return PARSE_HELP;
        }

        if (strncmp(argv[i], "--", 2) == 0) {
            const opt_spec_t *opt = find_opt(specs, spec_count, argv[i]);
            if (!opt) {
                set_err(errbuf, errbuf_sz, "unknown option for %s: '%s'", cmd_name, argv[i]);
                return PARSE_ERR;
            }

            if (i + 1 >= argc) {
                set_err(errbuf, errbuf_sz, "%s requires a value", opt->name);
                return PARSE_ERR;
            }

            const char *val = argv[++i];

            if (opt->type == OPT_STRING) {
                *(const char **)opt->out_ptr = val;
            } else if (opt->type == OPT_INT_POSITIVE) {
                int t;
                if (!parse_positive_int(val, &t)) {
                    set_err(errbuf, errbuf_sz, "%s must be a positive integer", opt->name);
                    return PARSE_ERR;
                }
                *(int *)opt->out_ptr = t;
            }

            continue;
        }

        set_err(errbuf, errbuf_sz, "unexpected value for %s: '%s'", cmd_name, argv[i]);
        return PARSE_ERR;
    }

    for (int i = 0; i < spec_count; i++) {
        if (!specs[i].required) continue;

        if (specs[i].type == OPT_STRING) {
            const char *s = *(const char **)specs[i].out_ptr;
            if (s == NULL) {
                set_err(errbuf, errbuf_sz, "missing required option %s", specs[i].name);
                return PARSE_ERR;
            }
        } else if (specs[i].type == OPT_INT_POSITIVE) {
            int v = *(int *)specs[i].out_ptr;
            if (v <= 0) {
                set_err(errbuf, errbuf_sz, "missing required option %s", specs[i].name);
                return PARSE_ERR;
            }
        }
    }

    return PARSE_OK;
}