cmake_minimum_required(VERSION 3.20)
project(industrial_motor_controller VERSION 0.1.0 LANGUAGES CXX)

option(BUILD_TESTING "Build host-side tests" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(motor_control STATIC
    firmware/motor_control/src/transforms.cpp
    firmware/motor_control/src/pi_controller.cpp
    firmware/motor_control/src/velocity_controller.cpp
    firmware/application/src/drive_state.cpp
    firmware/application/src/fault_manager.cpp
)
target_include_directories(motor_control PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/motor_control/include
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/application/include
)
if(MSVC)
    target_compile_options(motor_control PRIVATE /W4)
else()
    target_compile_options(motor_control PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

add_executable(motor_demo simulation/src/motor_demo.cpp)
target_link_libraries(motor_demo PRIVATE motor_control)

find_program(ARM_NONE_EABI_GCC arm-none-eabi-gcc)
if(ARM_NONE_EABI_GCC)
    add_custom_target(nucleo-g474re-blink
        COMMAND cmake -S ${CMAKE_CURRENT_SOURCE_DIR}/firmware/blink_test
                      -B ${CMAKE_BINARY_DIR}/nucleo-g474re-blink
                      -DCMAKE_BUILD_TYPE=Release
        COMMAND cmake --build ${CMAKE_BINARY_DIR}/nucleo-g474re-blink --parallel
        COMMENT "Building NUCLEO-G474RE LED blink firmware"
        VERBATIM
    )
endif()

if(BUILD_TESTING)
    enable_testing()
    add_executable(motor_tests tests/test_control.cpp)
    target_link_libraries(motor_tests PRIVATE motor_control)
    add_test(NAME host_motor_tests COMMAND motor_tests)
endif()

# TODO: Add a separate cross-compilation toolchain and MCU firmware target;
# never compile host mock code into a production hardware build.
