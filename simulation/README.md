# SYS-03 / SYS-08 — Simulation

`motor_demo.cpp` is intentionally a **toy first-order speed-response illustration**, not a calibrated BLDC/PMSM physics model. It verifies only software plumbing; never use it to choose safe current limits, controller gains or hardware ratings.

## TODO
- [ ] Add electrical d/q model, mechanical inertia/load/friction and discretization.
- [ ] Measure and document actual motor R, Ld/Lq, Kv/Ke, pole pairs and encoder offset.
- [ ] Simulate current sensors, ADC noise, latency, saturation and inverter dead time.
- [ ] Compare against physical bench measurements before tuning target firmware.
