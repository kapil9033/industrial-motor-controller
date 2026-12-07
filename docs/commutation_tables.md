# Commutation table evidence

## M13 status

The software supports an explicit six-entry forward table and six-entry
reverse table. The DB42S03 profile contributes only the user-observed Hall
sequence `6 -> 2 -> 3 -> 1 -> 5 -> 4`. It defines logical sensor direction.
It does not identify U/V/W motor phases, mechanical rotation direction, or
which L6398 input pair must be asserted for a Hall state.

No DB42S03 commutation table is present in the repository. The production
configuration stays unconfigured and requests the L6398 logical all-off
command for every Hall code. A `CommutationTable` supplied to the host model
must have one entry for every Hall code, but the model does not make it an
installed motor calibration.

| Hall code | Logical forward source | Forward gate pattern | Logical reverse source | Reverse gate pattern |
| --- | --- | --- | --- | --- |
| 6 | User-observed Hall cycle | Unassigned | Opposite observed cycle | Unassigned |
| 2 | User-observed Hall cycle | Unassigned | Opposite observed cycle | Unassigned |
| 3 | User-observed Hall cycle | Unassigned | Opposite observed cycle | Unassigned |
| 1 | User-observed Hall cycle | Unassigned | Opposite observed cycle | Unassigned |
| 5 | User-observed Hall cycle | Unassigned | Opposite observed cycle | Unassigned |
| 4 | User-observed Hall cycle | Unassigned | Opposite observed cycle | Unassigned |

The table fixture in `tests/test_six_step_drive.cpp` is a synthetic test
fixture. It verifies array indexing, direction selection and fail-off behavior.
It must never be copied into target configuration or used to drive the motor.

## DB42S03 candidate from the motor drawing

With the STM32 bit order `H1=bit0`, `H2=bit1`, `H3=bit2`, the drawing chart
maps the logical forward sequence `6 -> 2 -> 3 -> 1 -> 5 -> 4` to these
portable gate roles:

| Hall code | U | V | W |
| --- | --- | --- | --- |
| 6 | HI | X | LOW |
| 2 | HI | LOW | X |
| 3 | X | LOW | HI |
| 1 | LOW | X | HI |
| 5 | LOW | HI | X |
| 4 | X | HI | LOW |

The table is retained as `DB42S03HallProfile::commutation_table` for host
modeling and target-side software configuration/preview. The user reports
physical Hall/phase mapping verification, reflected by
`physical_mapping_qualified=true`; no detailed measurement record or
driver-side waveform evidence is present here. The current motor-run main
does not set PWM duty or request a start. HI is HIN high/LIN low, LOW is
HIN low/LIN low, and X is HIN low/LIN high.

## Required source for each future entry

Each row needs a reviewed record that identifies the motor phase connected to
each inverter output, the Hall position, the intended phase current path,
L6398 HIN/LIN levels at the driver input, and measured resulting torque
direction. Record the bench configuration, voltage and current limit,
instrumentation, gate-disable result, raw Hall state and reviewer. Establish
the forward entries first, then measure the reverse entries independently or
derive and review them from the verified phase relationship.

The L6398 logical all-off command is HIN LOW and LIN HIGH for every phase.
The M12 USB-only readings did not establish those values at powered driver
inputs. Do not treat a timer disabled state or a floating MCU pin as this
command. See the M11 protection review before any alignment work.
