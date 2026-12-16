cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(stm32g474re_motor_run_test LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)


option(M55_ENABLE_ADC_OBSERVATION "Build raw ADC diagnostic acquisition" OFF)

option(M55_ENABLE_HALL_GPIO
    "Sample Hall inputs after electrical verification" ON)

# Bench run image. Only M55_ENABLE_MOTOR_OUTPUT and M55_BENCH_MAX_DUTY_PERCENT are fixed
# at build time. Every other M55_BENCH_* value is just what the image boots with: the
# operator changes it at run time over the UART (CONFIG, SET <KEY> <VALUE>, DEFAULTS), so
# one flash is enough. See README.md for the full table and the safety notes.
#   OFF (default) = output-disabled diagnostics image (START answers OUTPUT BUILD DISABLED).
#   ON            = START can drive the motor (duty-capped, time-limited, Hall-stale protected).
option(M55_ENABLE_MOTOR_OUTPUT "Allow START to drive TIM1 PWM outputs (bench use)" OFF)
set(M55_BENCH_MAX_DUTY_PERCENT 20 CACHE STRING
    "Hard build-time ceiling for the bench duty, also enforced by the PWM adapter (1..20). Not changeable at run time")
option(M55_BENCH_SWEEP
       "Boot default mode: open-loop sweep/hold instead of the Hall run (runtime: SET MODE)" OFF)
set(M55_BENCH_SWEEP_STEP_MS 300 CACHE STRING
    "Boot default sweep/hold step time in ms, 50..5000 (runtime: SET STEPMS)")
set(M55_BENCH_SWEEP_ONLY_STEP -1 CACHE STRING
    "Boot default with M55_BENCH_SWEEP=ON: -1 = sweep all six patterns, 0..5 = hold that pattern (runtime: SET MODE HOLDn)")
option(M55_BENCH_REVERSE
       "Boot default direction: reversed table, forward table with high and low sides swapped (runtime: SET DIR)" OFF)
set(M55_BENCH_DUTY_PERCENT 5 CACHE STRING
    "Boot default PWM duty in percent, 1..M55_BENCH_MAX_DUTY_PERCENT (runtime: SET DUTY)")
set(M55_BENCH_MAX_RUN_MS 5000 CACHE STRING
    "Boot default automatic stop after this many ms, 100..60000 (runtime: SET RUNMS)")
set(M55_BENCH_HALL_STALE_MS 1000 CACHE STRING
    "Boot default: stop and latch a fault after this many ms without a Hall edge, 50..5000 (runtime: SET STALEMS)")

set(M55_TIM1_DEADTIME_DTG 32 CACHE STRING
    "TIM1 DTG value in the linear 0..127 encoding (default 2 us at HSI16)")

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(STARTUP "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/startup_stm32g474xx.s")
set(LINKER_SCRIPT "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/STM32G474RETX_FLASH.ld")

add_executable(stm32g474re_motor_run_test
    "${STARTUP}"
    main.cpp
    stm32_tim1_pwm_adapter.cpp
    stm32_adc_observation.cpp
    "${PROJECT_ROOT}/firmware/application/src/feedback_loop.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/hall_speed_estimator.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/hall_speed_tracker.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/velocity_controller.cpp"
    "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/hall_gpio_adapter.c"
    "${PROJECT_ROOT}/firmware/motor_control/src/hall_decoder.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/pi_controller.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/six_step_current_controller.cpp"
    "${PROJECT_ROOT}/firmware/communication/src/hall_telemetry.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/six_step_commutation.cpp"
    "${PROJECT_ROOT}/firmware/application/src/drive_state.cpp"
    "${PROJECT_ROOT}/firmware/application/src/fault_manager.cpp"
    "${PROJECT_ROOT}/firmware/application/src/six_step_drive.cpp"
    "${PROJECT_ROOT}/firmware/application/src/motor_run_gate.cpp"
    "${PROJECT_ROOT}/firmware/application/src/motor_run_executor.cpp"
)

target_include_directories(stm32g474re_motor_run_test PRIVATE
    "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics"
    "${PROJECT_ROOT}/firmware/motor_control/include"
    "${PROJECT_ROOT}/firmware/application/include"
    "${PROJECT_ROOT}/firmware/communication/include"
    "${PROJECT_ROOT}/firmware/include"
)
target_compile_definitions(stm32g474re_motor_run_test PRIVATE
    $<$<BOOL:${M55_ENABLE_ADC_OBSERVATION}>:M55_ENABLE_ADC_OBSERVATION>
    # Sole definition of the physical-output build flag (1 only if -DM55_ENABLE_MOTOR_OUTPUT=ON).
    M55_ENABLE_MOTOR_OUTPUT=$<BOOL:${M55_ENABLE_MOTOR_OUTPUT}>
    M55_BENCH_DUTY_PERCENT=${M55_BENCH_DUTY_PERCENT}
    M55_BENCH_MAX_DUTY_PERCENT=${M55_BENCH_MAX_DUTY_PERCENT}
    M55_BENCH_SWEEP=$<BOOL:${M55_BENCH_SWEEP}>
    M55_BENCH_REVERSE=$<BOOL:${M55_BENCH_REVERSE}>
    M55_BENCH_SWEEP_STEP_MS=${M55_BENCH_SWEEP_STEP_MS}
    M55_BENCH_SWEEP_ONLY_STEP=${M55_BENCH_SWEEP_ONLY_STEP}
    M55_BENCH_MAX_RUN_MS=${M55_BENCH_MAX_RUN_MS}
    M55_BENCH_HALL_STALE_MS=${M55_BENCH_HALL_STALE_MS}
    M55_ENABLE_HALL_GPIO=$<BOOL:${M55_ENABLE_HALL_GPIO}>
    M55_TIM1_DEADTIME_DTG=${M55_TIM1_DEADTIME_DTG}
)

set(M55_CORE_FLAGS -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)
target_compile_options(stm32g474re_motor_run_test PRIVATE
    ${M55_CORE_FLAGS}
    -ffreestanding
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
    -fno-unwind-tables
    -fno-asynchronous-unwind-tables
    -ffunction-sections
    -fdata-sections
    -Og -g3
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)
target_link_options(stm32g474re_motor_run_test PRIVATE
    ${M55_CORE_FLAGS}
    -nostartfiles
    -Wl,--gc-sections
    -Wl,--no-undefined
    -Wl,--print-memory-usage
    "-T${LINKER_SCRIPT}"
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/stm32g474re_motor_run_test.map"
)

set_property(TARGET stm32g474re_motor_run_test PROPERTY SUFFIX ".elf")

find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET stm32g474re_motor_run_test POST_BUILD
    COMMAND ${ARM_OBJCOPY} -O binary
        $<TARGET_FILE:stm32g474re_motor_run_test>
        ${CMAKE_CURRENT_BINARY_DIR}/stm32g474re_motor_run_test.bin
    COMMENT "Creating stm32g474re_motor_run_test.bin"
)
