# Serial Lab – High-Level Design (HLD)

## 1. Purpose
This document describes the high-level design of **Serial Lab**, a command-line tool (CLI) for communicating with serial-connected devices (USB-to-Serial). The project includes a **device simulator** and **end-to-end automation tests** so development and validation can be performed **without physical hardware**.

The HLD is intended for review before implementation to validate:
- component boundaries and responsibilities
- CLI contract (arguments, outputs, exit codes)
- reliability considerations and expected failure modes
- testing approach and determinism

---

## 2. Scope

### 2.1 In Scope

**C Core CLI Tool**
- Open a serial-like endpoint by path (e.g., `/dev/ttyUSB0`, `/dev/pts/N`)
- Write data with configurable line endings
- Read data using `select()` / `poll()` with timeouts
- Accumulate data in a bounded buffer
- Match expected responses using regular expressions
- Optional logging to a file
- Optional JSON output for machine-readable results
- Stable exit codes

**Python Simulation + Test Automation**
- Create pseudo-terminals (PTY) to emulate serial devices
- Run a simulated device process that responds to commands
- Pytest end-to-end tests that execute the C binary via `subprocess`
- Failure injection (timeouts, partial reads, noisy output), deterministic via seed

### 2.2 Out of Scope (Phase 1)
- Kernel driver development
- GUI
- Native Windows support without WSL
- Complex framed protocols (checksums, length-prefix)
- Persistence / database usage

---

## 3. System Context

### 3.1 Real Hardware Usage (Future)
The user runs:
serial_lab ... --port /dev/ttyUSB0

The tool communicates with a real serial device connected to the host.

### 3.2 Development / Testing Usage (Current)
The test harness:
1. Creates a PTY pair
2. Starts the Python device simulator on the PTY master
3. Runs the C CLI tool against the PTY slave path (`/dev/pts/N`)
4. Validates outputs, exit codes, and behavior

This provides realistic serial-like behavior without requiring actual hardware.

---

## 4. High-Level Architecture

### 4.1 Components

#### A) `serial_lab` (C CLI Tool)
Responsibilities:
- Argument parsing and validation
- Open/close port path
- Implement read/write loops with timeouts
- Implement response matching and result reporting
- Produce human-readable output and optional JSON output
- Return stable exit codes
- Optional logging

#### B) `sim_device` (Python Device Simulator)
Responsibilities:
- Implement a line-based command/response protocol
- Emulate device behaviors including delays, partial responses, silence, and noise
- Support behavior profiles (basic / chatty / flaky)
- Provide deterministic flaky behavior using a seed

#### C) `pytest` Suite (Python)
Responsibilities:
- Fixtures for PTY setup and teardown
- Launching the simulator as a subprocess
- Executing the C binary via subprocess
- Asserting stdout/stderr, exit codes, and JSON schemas
- Validating robustness via fault-injection scenarios

---

## 5. Data Flow

### 5.1 `send` Command
1. Parse CLI arguments
2. Open port path
3. Write payload (+ optional EOL)
4. Close port
5. Print result (human or JSON)
6. Exit with status code

### 5.2 `expect` Command
1. Parse CLI arguments
2. Compile regex (fail fast if invalid)
3. Open port path
4. Write request (+ optional EOL)
5. Loop until match or timeout:
   - Wait for readable FD using `select()` / `poll()`
   - Read chunk
   - Append to buffer (bounded by `max-bytes`)
   - Scan buffer using regex
6. On match: emit success output + exit code 0
7. On timeout: emit timeout output + exit code 3
8. On I/O error: emit error output + exit code 4

---

## 6. CLI Contract (MVP)

### 6.1 Commands

#### `serial_lab send`
Sends a single message and exits.

**Required**
- `--port <path>`
- `--data <string>`

**Optional**
- `--eol lf|crlf|none` (default: `lf`)
- `--timeout <sec>` (default: `1.0`)
- `--log <file>`
- `--json`

#### `serial_lab expect`
Sends a message and waits for an expected response.

**Required**
- `--port <path>`
- `--send <string>`
- `--match <regex>`

**Optional**
- `--eol lf|crlf|none` (default: `lf`)
- `--timeout <sec>` (default: `1.0`)
- `--max-bytes <n>` (default: `4096`)
- `--log <file>`
- `--json`

---

## 7. Exit Codes

| Code | Meaning |
|------|--------|
| 0 | Success |
| 2 | Invalid arguments |
| 3 | Timeout |
| 4 | I/O error |
| 5 | Invalid regex |

---

## 8. Output Contract

### 8.1 JSON Output (`--json`)

**Send success**
```json
{"ok":true,"cmd":"send","port":"/dev/pts/7","sent":"PING","sent_bytes":5}
```
**Expect success**
```json
{"ok":true,"cmd":"expect","port":"/dev/pts/7","matched":true,"match":"PONG","response":"PONG\n","elapsed_ms":23}
```
**Error**
```json
{"ok":false,"cmd":"expect","error":{"code":"TIMEOUT","message":"No match within timeout"}}
```

## 9. Device Simulation Design

### 9.1 Protocol
- Line-based ASCII protocol
- Input is split on `\n` (accepts `\r\n`)
- Simulator may emit unsolicited output depending on profile

### 9.2 Supported Commands (MVP)

| Command | Behavior |
|------|---------|
| `PING` | Responds with `PONG\n` |
| `ECHO <text>` | Responds with `<text>\n` |
| `STATUS` | Responds with `OK TEMP=<float> V=<float>\n` |
| `SLOW <ms>` | Waits `<ms>` milliseconds, then responds with `DONE\n` |
| `SPLIT` | Sends `PO`, then later `NG\n` (partial-read test) |
| `SILENT` | Sends no response (timeout test) |
| `FAIL` | Responds with `ERR CODE=123\n` |

### 9.3 Simulation Profiles

- **basic**  
  Deterministic behavior, always responds correctly.

- **chatty**  
  Emits unsolicited output periodically to simulate noisy devices.

- **flaky**  
  Injects delays, partial responses, and silence.  
  Behavior is deterministic when a fixed random seed is provided.

---

## 10. Reliability and Edge Case Considerations

### 10.1 Partial Reads and Fragmentation
- Responses may arrive split across multiple reads.
- Matching logic must handle patterns that span read boundaries.
- Delimiters (`\r`, `\n`) may be split across reads.

### 10.2 Timeout Handling
- The CLI must never block indefinitely.
- All read operations must be bounded by a timeout using `select()` or `poll()`.
- Remaining time must be recalculated on each iteration.

### 10.3 Buffer Growth Control
- Incoming data is accumulated in a bounded buffer.
- Buffer size is capped using the `--max-bytes` option.
- **Phase 1 policy:** drop oldest bytes when the limit is exceeded.

### 10.4 Unexpected or Non-UTF8 Data
- Data is treated as raw bytes internally.
- Best-effort decoding is used for display and JSON output.
- Non-decodable bytes must not crash the process.

### 10.5 Graceful Shutdown
- All file descriptors must be closed on exit.
- Logs must be flushed before termination.
- Exit codes must reflect the final outcome.

---

## 11. Testing Strategy

### 11.1 Primary Focus: End-to-End Testing
End-to-end tests are the primary validation mechanism.

Each test:
1. Creates a PTY pair
2. Starts the Python device simulator
3. Runs the `serial_lab` CLI against the PTY slave
4. Asserts:
   - exit code
   - stdout / JSON output
   - expected behavior (match, timeout, error)

### 11.2 Coverage Targets

- Successful `send`
- Successful `expect` match
- Timeout behavior (`SILENT`)
- Partial read handling (`SPLIT`)
- Invalid regex handling
- Invalid argument handling
- I/O error handling (invalid port path)
- Noisy output handling (`chatty` profile)

### 11.3 Determinism
- Flaky scenarios must use fixed random seeds.
- Tests must be repeatable locally and in CI.

---

## 12. Build and CI

### 12.1 Build
- Build is performed via `Makefile`.
- Output binary: `bin/serial_lab`.
- Compiler: `gcc` or `clang` under Linux / WSL.

### 12.2 Test Execution
- Tests are executed using `pytest`.
- The CI pipeline:
  1. Builds the C binary
  2. Runs the Python test suite
  3. Fails on any test failure or non-zero exit code

### 12.3 Docker (Optional)
- A Docker image may be provided to:
  - Build the CLI tool
  - Run the full test suite
- Ensures consistent and reproducible environments.

---

## 13. Milestones

### Milestone 1: CLI MVP
- `send` and `expect` commands implemented
- Stable exit codes
- JSON output contract finalized

### Milestone 2: Simulation and E2E Tests
- Python device simulator implemented
- PTY-based test harness implemented
- End-to-end coverage for success and failure scenarios

### Milestone 3: Hardening
- Chatty and flaky profiles
- Buffer limit enforcement
- Improved logging and diagnostics

---

## 14. Open Review Questions

- Should the buffer overflow policy be “drop oldest” or “fail fast”?
- Should all commands include `elapsed_ms` in JSON output?
- Should logging support structured formats (e.g., JSONL)?
- Should the simulator always run as an external process, or be embedded for faster tests?

---

## Appendix – Repository Layout

serial-lab/
README.md
SPEC.md
HLD.md
src/ # C implementation
tests/ # Python simulator and pytest suite
docker/ # Optional Docker environment
Makefile