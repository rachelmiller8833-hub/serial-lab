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

## CLI Examples

### General help
```bash
./serial_lab --help
```

### Send command
```bash
./serial_lab send --port /dev/ttyUSB0 --data "PING"
```

### Expect command
```bash
./serial_lab expect --port /dev/ttyUSB0 --match "OK"
```

## What Is NOT Implemented Yet

The following components are intentionally not implemented at this stage
and will be added in later phases:

- Serial / PTY communication
- Opening and configuring a real serial port
- Reading or writing data to a device
- Runtime timeout handling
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

---

## Build & Run

```bash
make
./serial_lab --help
```

## Planned Next Steps
- Phase 2: Serial port opening and basic I/O (PTY-based)
- Phase 3: Device simulation
- Phase 4: Automated end-to-end tests

