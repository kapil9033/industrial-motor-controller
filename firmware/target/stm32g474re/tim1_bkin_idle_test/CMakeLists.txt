cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(stm32g474re_tim1_bkin_idle_test LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

get_filename_component(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(STARTUP "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/startup_stm32g474xx.s")
set(LINKER_SCRIPT "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/STM32G474RETX_FLASH.ld")

add_executable(stm32g474re_tim1_bkin_idle_test
    "${STARTUP}"
    main.c
)

set(MCU_FLAGS -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)
target_compile_options(stm32g474re_tim1_bkin_idle_test PRIVATE
    ${MCU_FLAGS}
    -ffreestanding
    -fno-builtin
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
target_link_options(stm32g474re_tim1_bkin_idle_test PRIVATE
    ${MCU_FLAGS}
    -nostartfiles
    -nostdlib
    -Wl,--gc-sections
    -Wl,--no-undefined
    -Wl,--print-memory-usage
    "-T${LINKER_SCRIPT}"
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/stm32g474re_tim1_bkin_idle_test.map"
)

set_property(TARGET stm32g474re_tim1_bkin_idle_test PROPERTY SUFFIX ".elf")

find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET stm32g474re_tim1_bkin_idle_test POST_BUILD
    COMMAND ${ARM_OBJCOPY} -O binary
        $<TARGET_FILE:stm32g474re_tim1_bkin_idle_test>
        ${CMAKE_CURRENT_BINARY_DIR}/stm32g474re_tim1_bkin_idle_test.bin
    COMMENT "Creating stm32g474re_tim1_bkin_idle_test.bin"
)
