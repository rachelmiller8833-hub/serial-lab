#ifndef SERIAL_LAB_H
#define SERIAL_LAB_H

typedef enum {
    SL_EXIT_OK = 0,
    SL_EXIT_INVALID_ARGS = 1,
    SL_EXIT_INTERNAL_ERROR = 2,
    SL_ERR_IO = 3,
    SL_EXIT_TIMEOUT = 4
} sl_exit_code_t;

#endif /* SERIAL_LAB_H */
