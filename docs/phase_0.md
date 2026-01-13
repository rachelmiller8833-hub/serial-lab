# Phase 0 – Project Infrastructure

## Goal

Establish a stable and minimal project foundation before implementing any serial communication logic.

## In Scope

- Repository structure
- Working Makefile
- CLI entry point
- Help output
- Defined exit codes

## Out of Scope

- Serial or PTY communication
- Device simulation
- Automated tests
- Logging
- JSON output
- Advanced CLI argument parsing

## Deliverables

- Buildable project (`make`)
- Binary named `serial_lab`
- `--help` output
- Defined exit codes
- Documentation

## Exit Criteria

Phase 0 is considered complete when:
- `make` succeeds
- `./serial_lab --help` works
- Invalid arguments return a non-zero exit code
- Documentation is present