# Definition of the Serial Number schema for identifying AridLink 1 Boards

For the identification of AridLink 1 boards, the following serial number schema is used:

AL1-P-2653-0000

Where:
- AL1: Static identifier for the project (AridLink 1)
- P: Board type identifier: P for production, T for test units or prototypes and D for development units. X denotes an unofficial serial number used for a self-built board, not acquired from maintainers of the project.
- 2653: The ISO year and week that the board was produced (two-digit ISO week-year followed by two-digit ISO week)
- 0000: Individual unit number, counting across all types (P/T/D), which resets every week and starts at 0000

## Notes and guidelines
If you develop and maintain a fork of AridLink 1, which has major differences from AridLink 1, please change the prefix of your serial number scheme to something other than AL1.

Additionally, **if you are building your own AridLink 1 board from scratch** you will have to define your own serial number for it. **In that case, you must maintain the other guidelines of the schema, while changing the board type identifier to X**. For instance, your self-issued serial number might look like: AL1-X-2653-0000.

Official serial numbers issued by the project maintainers are logged in a private registry.
