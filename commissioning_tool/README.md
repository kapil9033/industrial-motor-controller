# SYS-07 — Commissioning software

The initial `cli.py` provides offline placeholder functionality **only**; it does not connect to a serial port or send motor-enable commands.

## TODO
- [ ] Specify versioned USB/serial protocol with CRC, bounds and error semantics.
- [ ] Implement read-only device discovery and diagnostics first.
- [ ] Add configuration validation and atomic parameter writes.
- [ ] Build a PySide6 GUI with scope, motor profiles, plots and fault history.
- [ ] Threat-model debug, firmware update and authorization paths.
