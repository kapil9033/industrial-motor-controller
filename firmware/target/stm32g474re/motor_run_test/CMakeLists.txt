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

# Bench first-spin build. OFF (default) = output-disabled diagnostics image, identical
# to the previous behaviour. ON = START over UART can drive the motor (low duty,
# time-limited, Hall-stale protected). Pass -DM55_ENABLE_MOTOR_OUTPUT=ON explicitly.
option(M55_ENABLE_MOTOR_OUTPUT "Allow START to drive TIM1 PWM outputs (bench use)" OFF)
option(M55_BENCH_SWEEP
       "Bench START runs an open-loop six-step sweep (prints Hall after each step) instead of Hall-commutated run" OFF)
set(M55_BENCH_SWEEP_STEP_MS 300 CACHE STRING
    "Open-loop sweep: milliseconds per commutation step (50..5000)")
set(M55_BENCH_SWEEP_ONLY_STEP -1 CACHE STRING
    "-1 = sweep all six patterns; 0..5 = hold only that pattern index for 6 steps (for meter/scope probing)")
option(M55_BENCH_REVERSE "Bench Hall run uses a true reversed table (forward table, high and low sides swapped)" OFF)
set(M55_BENCH_DUTY_PERCENT 5 CACHE STRING
    "Fixed PWM duty in percent for bench run (1..20)")
set(M55_BENCH_MAX_RUN_MS 5000 CACHE STRING
    "Automatic stop this many ms after START")
set(M55_BENCH_HALL_STALE_MS 500 CACHE STRING
    "Stop and latch a fault if no Hall transition for this many ms while running")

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
