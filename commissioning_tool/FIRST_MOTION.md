# First-motion prototype: DB42S02 + X-NUCLEO-IHM08M1

This milestone deliberately separates **software UI simulation** from **physical motor firmware**. Nothing here will energize your motor.

## Offline GUI

On macOS with a Python installation that includes Tkinter:

```sh
python3 commissioning_tool/motion_demo_gui.py
```

Use Forward, Stop/Ramp Down, and Reverse; inspect simulated RPM and fault behavior. The slider is bounded to 500 RPM in the **simulation only** (not a validated hardware startup limit).

To run its standard-library-only tests:

```sh
python3 -m unittest discover -s tests -p 'test_motion_model.py' -v
```

Note: some Homebrew Python builds do not include Tk; use an appropriate Tk-enabled Python distribution if `import tkinter` fails.

## Firmware development order

1. Generate a STM32CubeIDE project with **NUCLEO-G474RE** and the actual revision of **X-NUCLEO-IHM08M1**; keep it separate from the existing host CMake target.
2. Determine whether your exact board/MCSDK version has a supported project combination. If supported, generate a sensored six-step drive with Hall feedback, otherwise adapt only after checking pin mappings against both schematics.
3. Verify motor phase and Hall wiring from the Nanotec datasheet, plus Hall logic levels and firmware polarity.
4. With motor supply disconnected, validate PWM pins, complementarity, dead time, shutdown behavior, current-sense configuration and fault input state.
5. Perform controlled electrical/safety bring-up: emergency power disconnect, current-limited supply, mechanical fixture and appropriately engineered current protection.
6. Integrate speed telemetry via USB CDC or ST-LINK VCP. Start with read-only status before remote commands.
7. Implement a command parser with explicit enable authorization, status/error replies, heartbeat, speed and acceleration limits and stop-before-reverse interlock.
8. Only after the motor drive is repeatable and protected: implement own six-step commutation / FOC and compare behavior with the ST reference firmware.

## Open integration questions

- Exact NUCLEO-G474RE and X-NUCLEO-IHM08M1 PCB revisions?
- Motor shaft fixture and power supply model?
- Actual Hall sensor output voltage and pullup arrangements?
- Jumper/solder configuration and pinout for three-shunt sensing?
- ST MCSDK / STM32CubeIDE versions?

For wiring and motor parameters see [prototype_db42s02.md](../docs/prototype_db42s02.md).
