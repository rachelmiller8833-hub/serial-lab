# Serial Lab - Phase 1 CLI Spec
This document defines the complete command-line interface contract
for Phase 1 of the Serial Lab project.

At this stage, no serial I/O is performed.
The purpose of this phase is to define a stable and reviewable CLI API
before implementing any hardware-related logic.

## Commands

### send
Usage:
serial_lab send --port <path> --data <string> [--timeout <ms>]

Required:
--port <path>
--data <string>

Optional:
--timeout <ms>  (positive integer)

### expect
Usage:
serial_lab expect --port <path> --match <string> [--timeout <ms>]

Required:
--port <path>
--match <string>

Optional:
--timeout <ms>  (positive integer)

## Help
serial_lab --help
serial_lab send --help
serial_lab expect --help

## Usage errors
On any invalid input:
- print error to stderr
- print relevant usage to stderr
- exit SL_ERR_USAGE
