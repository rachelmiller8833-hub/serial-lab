# Phase 3 – Serial Read, Timeout & Expect Logic

## Goal

Complete the `expect` command by adding real serial input handling,
timeout control, and data matching, while preserving a clean,
script-friendly CLI contract.

---

## Scope

Phase 3 focuses exclusively on:

- Reading data from a serial port
- Waiting for expected output
- Handling timeouts and error conditions
- Supporting streamed input (partial reads)

Out of scope:
- Regex or complex pattern matching
- Protocol-level parsing
- Device simulation
- Automated tests

---

## Implemented Features

### Serial Input
- The serial port is opened in blocking mode.
- Input readiness is detected using `poll()`.
- Actual data transfer is performed using `read()`.

### Timeout Handling
- Optional `--timeout <ms>` argument.
- Time is tracked using `CLOCK_MONOTONIC` to avoid wall-clock changes.
- Timeouts are enforced deterministically.

### Rolling Buffer
- Incoming data is accumulated in a fixed-size rolling buffer.
- Older data is discarded when capacity is exceeded.
- Buffer size is derived from:
  - Maximum read chunk size
  - Length of the expected match string
- This guarantees correct matching across read boundaries.

### Matching Logic
- Simple substring matching (no regex).
- Matching works even if the expected string arrives in multiple chunks.
- The command exits immediately when a match is detected.

### Error Handling
- I/O errors (open, poll, read, EOF) result in exit code `3`.
- Timeout results in exit code `4`.
- All errors are reported to stderr only.
- No stdout output on success.

### Resource Management
- All resources (file descriptors, buffers) are released via a single
  `goto cleanup` path.
- This ensures correctness and prevents leaks in all exit paths.

---

## Exit Codes

| Code | Meaning   |
|----|-----------|
| 0  | Match found |
| 3  | I/O error   |
| 4  | Timeout    |

---

## Manual Verification

Phase 3 was validated manually using pseudo-terminals (`socat`):

- Successful match
- Match split across multiple reads
- Timeout behavior
- I/O error and EOF handling

No physical hardware was required.

---

## Outcome

At the end of Phase 3:

- `send` and `expect` are both fully functional.
- The tool can interact with real or simulated serial devices.
- The codebase is stable and ready for automated testing and simulation.

The project is now prepared for Phase 4: PTY-based simulation
and test automation.
