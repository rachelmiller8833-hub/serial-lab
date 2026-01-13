# Serial Lab

Serial Lab is a command-line tool for communicating with external devices over a serial interface.
The project is developed incrementally and includes a full device simulation and automated testing.

## Current Status

**Phase 0 – Project infrastructure**

At this stage, the project includes:
- Repository structure
- Build system (Makefile)
- CLI entry point
- Help output and exit codes

No serial communication is implemented yet.

## What is NOT implemented yet

- Serial / PTY communication
- Device simulation
- Automated tests
- Advanced argument parsing
- Logging or JSON output

## Build & Run

```bash
make
./serial_lab --help
