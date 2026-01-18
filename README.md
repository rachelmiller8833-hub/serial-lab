# Serial Lab

Serial Lab is a command-line tool for communicating with external devices over a serial interface (USB-to-Serial).
The project is developed incrementally, with a strong focus on clear CLI contracts, modular design, and testability.

The final goal is to support real serial communication, full device simulation, and automated end-to-end testing — without requiring physical hardware during development.

---

## Current Status

### ✅ Phase 0 – Project Infrastructure (Completed)

- Repository structure
- Build system (Makefile)
- CLI entry point
- Global `--help`
- Defined exit codes

---

### ✅ Phase 1 – CLI Parsing & Command Contracts (Completed)

At this stage, the CLI interface is fully defined and stable.

Implemented features:
- Supported commands:
  - `serial_lab send`
  - `serial_lab expect`
- Full argument parsing and validation
- Required vs optional flags
- Consistent usage errors and exit codes
- Command-specific `--help`
- Clear separation between:
  - CLI routing (`main`)
  - Command handling (`commands`)
  - Generic argument parsing (`cli_parse`)

⚠️ No actual serial communication is performed yet.

For the full Phase 1 CLI specification, see:
docs/phase_1.md

---

### ✅ Phase 2 – Serial Port Open & Basic Write (Completed)

Phase 2 introduces real I/O to the project.

Implemented features:
- Opening a serial port by path (e.g. `/dev/pts/X`)
- Writing data to the port
- Optional End-Of-Line handling (`none`, `lf`, `crlf`)
- Clean resource management (open / write / close)
- Consistent I/O error handling
- Silent operation on success (stderr-only errors)

The `send` command now performs actual serial output.
The `expect` command remains a stub and will be implemented in Phase 3.

For details, see:
docs/phase-2.md

---

## CLI Examples

### General help
```bash
./serial_lab --help
```

### Send command
```bash
./serial_lab send --port /dev/ttyUSB0 --data "PING" --eol crlf
```
Many devices require an EOL sequence to process commands.

### Expect command
```bash
./serial_lab expect --port /dev/ttyUSB0 --match "OK"
```
(Note: expect is parsed but not implemented yet)

## What Is NOT Implemented Yet

The following components are intentionally deferred to later phases:

- Reading from the serial port
- Timeout handling
- Pattern matching / regex
- Device simulation
- Automated tests
- Logging or structured (e.g. JSON) output

---

## Design Principles

- **Contract-first CLI design**  
  The command-line interface is fully specified and validated before any I/O
  or hardware-related logic is implemented.

- **Separation of concerns**  
  CLI routing, argument parsing, command handling, and future serial logic
  are isolated into separate modules.

- **Hardware-independent development**  
  The project is designed to be developed and reviewed without requiring
  physical hardware.

- **Script-friendly behavior**  
  Commands are silent on success, report errors via stderr,
  and rely on exit codes for automation and testing.

---

## Build & Run
> Tested on Linux / WSL using pseudo-terminals (PTY).

```bash
make
./serial_lab --help
```

## Planned Next Steps
- Phase 3: Serial read, timeouts, and matching (`expect`)
- Phase 4: Device simulation (PTY-based)
- Phase 5: Automated end-to-end tests

