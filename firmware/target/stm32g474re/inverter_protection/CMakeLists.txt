cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(stm32g474re_inverter_protection LANGUAGES C ASM)

set(diagnostics_dir "${CMAKE_CURRENT_SOURCE_DIR}/../diagnostics")
set(linker_script "${diagnostics_dir}/STM32G474RETX_FLASH.ld")
add_executable(stm32g474re_inverter_protection
    "${diagnostics_dir}/startup_stm32g474xx.s"
    main.c
)
set_target_properties(stm32g474re_inverter_protection PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    SUFFIX ".elf"
    LINK_DEPENDS "${linker_script}"
)
set(core_flags -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)
target_compile_options(stm32g474re_inverter_protection PRIVATE
    ${core_flags}
    -ffreestanding -Os -Wall -Wextra -Wpedantic -Wconversion
)
target_link_options(stm32g474re_inverter_protection PRIVATE
    ${core_flags}
    -nostdlib
    "-T${linker_script}"
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/stm32g474re_inverter_protection.map"
    -Wl,--no-undefined
)
