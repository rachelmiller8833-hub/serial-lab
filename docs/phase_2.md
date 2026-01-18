# Phase 2 – Basic Serial Write

## Overview
Phase 2 is the first stage where Serial Lab performs real I/O.
The focus of this phase is minimal and intentional: opening a serial port,
writing data to it, and closing resources correctly.

---

## Implemented Features

### `send` Command
The `send` command now writes data to a serial port.

Supported options:
- `--port <path>` (required)
- `--data <string>` (required)
- `--eol <none|lf|crlf>` (optional, default: `none`)
- `--timeout <ms>` (parsed, not used in this phase)

Behavior:
- Opens the port using `open()`
- Writes the data string
- Appends EOL bytes if configured
- Closes the port
- Produces no output on success

---

## End-Of-Line (EOL)

| Mode | Bytes |
|------|-------|
| none | *(no bytes)* |
| lf | `\n` |
| crlf | `\r\n` |

EOL handling is explicit and configurable, as many serial devices require
specific line endings to process commands.

---

## Error Handling

- Success:
  - No output
  - Exit code `0`

- Invalid CLI usage:
  - Usage message
  - Exit code `1`

- I/O failures (open/write/close):
  - Error printed to `stderr`
  - Exit code `3`

- `expect` command:
  - Not implemented
  - Exit code `2`

`stdout` is kept clean to allow scripting and future piping.

---

## Resource Management
All file descriptors are closed in every execution path.
A single cleanup flow is used to avoid resource leaks
and prepare the codebase for more complex logic.

---

## Out of Scope
The following are intentionally not implemented in Phase 2:
- Reading from the port
- Timeouts
- Pattern matching / regex
- Device simulation
- Automated tests

---

## Result
Phase 2 establishes a clean and reliable foundation for serial output,
enabling future work on reading, timeouts, and full end-to-end communication.
