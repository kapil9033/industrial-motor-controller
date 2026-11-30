cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(stm32g474re_commissioning_diagnostics LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(STARTUP "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/startup_stm32g474xx.s")
set(LINKER_SCRIPT "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/STM32G474RETX_FLASH.ld")

add_executable(stm32g474re_commissioning_diagnostics
    "${STARTUP}"
    main.cpp
    "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/hall_gpio_adapter.c"
    "${PROJECT_ROOT}/firmware/motor_control/src/hall_decoder.cpp"
    "${PROJECT_ROOT}/firmware/motor_control/src/six_step_commutation.cpp"
    "${PROJECT_ROOT}/firmware/application/src/drive_state.cpp"
    "${PROJECT_ROOT}/firmware/application/src/fault_manager.cpp"
    "${PROJECT_ROOT}/firmware/application/src/six_step_drive.cpp"
)

target_include_directories(stm32g474re_commissioning_diagnostics PRIVATE
    "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics"
    "${PROJECT_ROOT}/firmware/motor_control/include"
    "${PROJECT_ROOT}/firmware/application/include"
)

set(M13_CORE_FLAGS -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)
target_compile_options(stm32g474re_commissioning_diagnostics PRIVATE
    ${M13_CORE_FLAGS}
    -ffreestanding
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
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
target_link_options(stm32g474re_commissioning_diagnostics PRIVATE
    ${M13_CORE_FLAGS}
    -nostartfiles
    -Wl,--gc-sections
    -Wl,--no-undefined
    -Wl,--print-memory-usage
    "-T${LINKER_SCRIPT}"
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/stm32g474re_commissioning_diagnostics.map"
)

set_property(TARGET stm32g474re_commissioning_diagnostics PROPERTY SUFFIX ".elf")


# Build-only diagnostics, no binary export or flash target.
