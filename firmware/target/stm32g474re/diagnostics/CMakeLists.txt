cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(stm32g474re_diagnostics C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(stm32g474re_diagnostics
    startup_stm32g474xx.s
    main.c
)

add_library(hall_gpio_adapter_prepared OBJECT hall_gpio_adapter.c)

target_compile_options(stm32g474re_diagnostics PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -ffreestanding
    -fno-builtin
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

target_compile_options(hall_gpio_adapter_prepared PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -ffreestanding
    -fno-builtin
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

target_link_options(stm32g474re_diagnostics PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -nostartfiles
    -nostdlib
    -Wl,--gc-sections
    -T${CMAKE_CURRENT_SOURCE_DIR}/STM32G474RETX_FLASH.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/stm32g474re_diagnostics.map
)

set_property(TARGET stm32g474re_diagnostics PROPERTY SUFFIX ".elf")

find_program(OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET stm32g474re_diagnostics POST_BUILD
    COMMAND ${OBJCOPY} -O binary
        $<TARGET_FILE:stm32g474re_diagnostics>
        ${CMAKE_BINARY_DIR}/stm32g474re_diagnostics.bin
    COMMENT "Creating stm32g474re_diagnostics.bin"
)
