cmake_minimum_required(VERSION 3.20)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

project(stm32g474re_hall_diagnostics LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(M8_ENABLE_HALL_GPIO
    "Initialize/read Hall GPIO after electrical approval" OFF)

get_filename_component(PROJECT_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)

add_executable(stm32g474re_hall_diagnostics
    "${PROJECT_ROOT}/firmware/target/stm32g474re/hall_integration/startup_hall_integration.s"
    main.cpp
    "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics/hall_gpio_adapter.c"
    "${PROJECT_ROOT}/firmware/motor_control/src/hall_decoder.cpp"
    "${PROJECT_ROOT}/firmware/communication/src/hall_telemetry.cpp"
)

target_include_directories(stm32g474re_hall_diagnostics PRIVATE
    "${PROJECT_ROOT}/firmware/target/stm32g474re/diagnostics"
    "${PROJECT_ROOT}/firmware/motor_control/include"
    "${PROJECT_ROOT}/firmware/communication/include"
)

if(M8_ENABLE_HALL_GPIO)
    target_compile_definitions(stm32g474re_hall_diagnostics PRIVATE
        M8_ENABLE_HALL_GPIO=1)
else()
    target_compile_definitions(stm32g474re_hall_diagnostics PRIVATE
        M8_ENABLE_HALL_GPIO=0)
endif()

set(M8_TARGET_WARNINGS
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
)

target_compile_options(stm32g474re_hall_diagnostics PRIVATE
    $<$<COMPILE_LANGUAGE:C,CXX>:-mcpu=cortex-m4>
    $<$<COMPILE_LANGUAGE:C,CXX>:-mthumb>
    $<$<COMPILE_LANGUAGE:C,CXX>:-mfloat-abi=hard>
    $<$<COMPILE_LANGUAGE:C,CXX>:-mfpu=fpv4-sp-d16>
    $<$<COMPILE_LANGUAGE:C,CXX>:-ffreestanding>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
    $<$<COMPILE_LANGUAGE:C,CXX>:-fno-unwind-tables>
    $<$<COMPILE_LANGUAGE:C,CXX>:-fno-asynchronous-unwind-tables>
    $<$<COMPILE_LANGUAGE:C,CXX>:-ffunction-sections>
    $<$<COMPILE_LANGUAGE:C,CXX>:-fdata-sections>
    $<$<COMPILE_LANGUAGE:C,CXX>:-Os>
    $<$<COMPILE_LANGUAGE:C,CXX>:${M8_TARGET_WARNINGS}>
)

target_link_options(stm32g474re_hall_diagnostics PRIVATE
    -mcpu=cortex-m4
    -mthumb
    -mfloat-abi=hard
    -mfpu=fpv4-sp-d16
    -nostartfiles
    -Wl,--gc-sections
    -Wl,--no-undefined
    -Wl,--print-memory-usage
    -T${PROJECT_ROOT}/firmware/target/stm32g474re/hall_integration/STM32G474RE_HALL_INTEGRATION.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/stm32g474re_hall_diagnostics.map
)

set_property(TARGET stm32g474re_hall_diagnostics PROPERTY SUFFIX ".elf")

find_program(ARM_OBJCOPY arm-none-eabi-objcopy REQUIRED)
add_custom_command(TARGET stm32g474re_hall_diagnostics POST_BUILD
    COMMAND ${ARM_OBJCOPY} -O binary
        $<TARGET_FILE:stm32g474re_hall_diagnostics>
        ${CMAKE_BINARY_DIR}/stm32g474re_hall_diagnostics.bin
    COMMENT "Creating stm32g474re_hall_diagnostics.bin"
)
