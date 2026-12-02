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

option(M55_ENABLE_MOTOR_OUTPUT "Explicitly permit motor-output code to compile" OFF)
if(M55_ENABLE_MOTOR_OUTPUT)
    message(FATAL_ERROR
        "M55 motor output remains build-disabled: enablement requires an approved "
        "independent hardware inhibit, verified BKIN route, measured commutation "
        "table and separate flash/run approval; see inverter_protection/README.md")
endif()

set(M55_TIM1_DEADTIME_DTG 32 CACHE STRING
    "TIM1 DTG value in the linear 0..127 encoding (default 2 us at HSI16)")

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(STARTUP "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/startup_stm32g474xx.s")
set(LINKER_SCRIPT "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/STM32G474RETX_FLASH.ld")

add_executable(stm32g474re_motor_run_test
    "${STARTUP}"
    main.cpp
    stm32_tim1_pwm_adapter.cpp
    "${PROJECT_ROOT}/firmware/motor_control/src/hall_decoder.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/six_step_commutation.cpp"
    "${PROJECT_ROOT}/firmware/application/src/drive_state.cpp"
    "${PROJECT_ROOT}/firmware/application/src/fault_manager.cpp"
    "${PROJECT_ROOT}/firmware/application/src/six_step_drive.cpp"
    "${PROJECT_ROOT}/firmware/application/src/motor_run_gate.cpp"
    "${PROJECT_ROOT}/firmware/application/src/motor_run_executor.cpp"
)

target_include_directories(stm32g474re_motor_run_test PRIVATE
    "${PROJECT_ROOT}/firmware/motor_control/include"
    "${PROJECT_ROOT}/firmware/application/include"
    "${PROJECT_ROOT}/firmware/include"
)
target_compile_definitions(stm32g474re_motor_run_test PRIVATE
    M55_ENABLE_MOTOR_OUTPUT=0
    M55_TIM1_DEADTIME_DTG=${M55_TIM1_DEADTIME_DTG}
)

set(M55_CORE_FLAGS -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)
target_compile_options(stm32g474re_motor_run_test PRIVATE
    ${M55_CORE_FLAGS}
    -ffreestanding
    -fno-exceptions
    -fno-rtti
    -fno-threadsafe-statics
    -fno-use-cxa-atexit
    -fno-unwind-tables
    -fno-asynchronous-unwind-tables
    -ffunction-sections
    -fdata-sections
    -Os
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
