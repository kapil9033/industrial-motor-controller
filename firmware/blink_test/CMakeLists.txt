cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(nucleo_g474re_blink C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
add_executable(nucleo_g474re_blink
    startup_stm32g474xx.s
    main.c
)

target_compile_options(nucleo_g474re_blink PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -ffreestanding
    -Wall
    -Wextra
    -Wpedantic
)

target_link_options(nucleo_g474re_blink PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -nostartfiles
    -nostdlib
    -T${CMAKE_CURRENT_SOURCE_DIR}/STM32G474RETX_FLASH.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/nucleo_g474re_blink.map
)

set_property(TARGET nucleo_g474re_blink PROPERTY SUFFIX ".elf")

find_program(OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET nucleo_g474re_blink POST_BUILD
    COMMAND ${OBJCOPY} -O binary
        $<TARGET_FILE:nucleo_g474re_blink>
        ${CMAKE_BINARY_DIR}/nucleo_g474re_blink.bin
    COMMENT "Creating nucleo_g474re_blink.bin"
)
