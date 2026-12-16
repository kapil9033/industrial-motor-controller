cmake_minimum_required(VERSION 3.20)
project(industrial_motor_controller VERSION 0.1.0 LANGUAGES C CXX)

option(BUILD_TESTING "Build host-side tests" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(motor_control STATIC
    firmware/motor_control/src/transforms.cpp
    firmware/motor_control/src/pi_controller.cpp
    firmware/motor_control/src/six_step_current_controller.cpp
    firmware/motor_control/src/velocity_controller.cpp
    firmware/motor_control/src/hall_decoder.cpp
    firmware/motor_control/src/hall_speed_estimator.cpp
    firmware/motor_control/src/hall_speed_tracker.cpp
    firmware/motor_control/src/six_step_commutation.cpp
    firmware/application/src/drive_state.cpp
    firmware/application/src/fault_manager.cpp
    firmware/application/src/motor_run_command.cpp
    firmware/application/src/six_step_drive.cpp
    firmware/application/src/motor_run_gate.cpp
    firmware/application/src/motor_run_executor.cpp
)
target_include_directories(motor_control PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/motor_control/include
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/application/include
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/include
)

add_library(hall_telemetry STATIC
    firmware/communication/src/hall_telemetry.cpp
    firmware/communication/src/motor_run_protocol.cpp
)
target_include_directories(hall_telemetry PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/firmware/communication/include
)
target_link_libraries(hall_telemetry PUBLIC motor_control)

if(MSVC)
    target_compile_options(motor_control PRIVATE /W4)
    target_compile_options(hall_telemetry PRIVATE /W4)
else()
    target_compile_options(motor_control PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    target_compile_options(hall_telemetry PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

add_executable(motor_demo simulation/src/motor_demo.cpp)
target_link_libraries(motor_demo PRIVATE motor_control)

if(BUILD_TESTING)
    enable_testing()

    # Phase 14C: host-only, non-actuating backend contract.
    add_library(motor_backend_host STATIC
        firmware/motor_control/motor_execution_request.c
        firmware/motor_control/motor_backend.c
        firmware/target/stm32g474re/stm32_motor_backend.c
    )
    target_include_directories(motor_backend_host PUBLIC
        firmware/motor_control
        firmware/target/stm32g474re
    )
    set_target_properties(motor_backend_host PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    add_executable(motor_backend_tests tests/test_motor_backend.c)
    target_link_libraries(motor_backend_tests PRIVATE motor_backend_host)
    set_target_properties(motor_backend_tests PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(motor_backend_host PRIVATE /W4)
        target_compile_options(motor_backend_tests PRIVATE /W4)
    else()
        target_compile_options(motor_backend_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
        target_compile_options(motor_backend_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME motor_backend_tests COMMAND motor_backend_tests)
    # Phase 16B.1: pure host-only C++ / C request boundary.
    add_library(execution_request_adapter_host STATIC
        firmware/application/src/execution_request_adapter.cpp
    )
    target_link_libraries(execution_request_adapter_host PUBLIC motor_control motor_backend_host)
    add_executable(execution_request_adapter_tests tests/test_execution_request_adapter.cpp)
    target_link_libraries(execution_request_adapter_tests PRIVATE execution_request_adapter_host)
    if(MSVC)
        target_compile_options(execution_request_adapter_host PRIVATE /W4)
        target_compile_options(execution_request_adapter_tests PRIVATE /W4)
    else()
        target_compile_options(execution_request_adapter_host PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
        target_compile_options(execution_request_adapter_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME execution_request_adapter_tests COMMAND execution_request_adapter_tests)
    # Phase 16B.2: simulation-only coordinator, never part of target builds.
    add_executable(mock_motor_coordinator_tests
        simulation/src/mock_motor_coordinator.cpp
        tests/test_mock_motor_coordinator.cpp)
    target_include_directories(mock_motor_coordinator_tests PRIVATE simulation/include)
    target_link_libraries(mock_motor_coordinator_tests PRIVATE execution_request_adapter_host)
    if(MSVC)
        target_compile_options(mock_motor_coordinator_tests PRIVATE /W4)
    else()
        target_compile_options(mock_motor_coordinator_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME mock_motor_coordinator_tests COMMAND mock_motor_coordinator_tests)
    # Phase 19B: fixed-capacity host-only multi-motor manager.
    add_executable(multi_motor_manager_tests
        simulation/src/multi_motor_manager.cpp
        simulation/src/mock_motor_coordinator.cpp
        tests/test_multi_motor_manager.cpp)
    target_include_directories(multi_motor_manager_tests PRIVATE simulation/include)
    target_link_libraries(multi_motor_manager_tests PRIVATE execution_request_adapter_host)
    if(MSVC)
        target_compile_options(multi_motor_manager_tests PRIVATE /W4)
    else()
        target_compile_options(multi_motor_manager_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME multi_motor_manager_tests COMMAND multi_motor_manager_tests)
    # Phase 20B/C: host-only normalized sensors and supervisory integration.
    add_executable(sensor_registry_tests simulation/src/sensor_registry.cpp tests/test_sensor_registry.cpp)
    target_include_directories(sensor_registry_tests PRIVATE simulation/include)
    add_test(NAME sensor_registry_tests COMMAND sensor_registry_tests)
    add_executable(peripheral_supervisor_tests
        simulation/src/peripheral_supervisor.cpp simulation/src/sensor_registry.cpp
        simulation/src/multi_motor_manager.cpp simulation/src/mock_motor_coordinator.cpp
        tests/test_peripheral_supervisor.cpp)
    target_include_directories(peripheral_supervisor_tests PRIVATE simulation/include)
    target_link_libraries(peripheral_supervisor_tests PRIVATE execution_request_adapter_host)
    foreach(target sensor_registry_tests peripheral_supervisor_tests)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
        endif()
    endforeach()
    add_test(NAME peripheral_supervisor_tests COMMAND peripheral_supervisor_tests)
    # Phase 21: integrated deterministic host scheduler.
    add_executable(system_scheduler_tests
        simulation/src/system_scheduler.cpp simulation/src/peripheral_supervisor.cpp
        simulation/src/sensor_registry.cpp simulation/src/multi_motor_manager.cpp
        simulation/src/mock_motor_coordinator.cpp tests/test_system_scheduler.cpp)
    target_include_directories(system_scheduler_tests PRIVATE simulation/include)
    target_link_libraries(system_scheduler_tests PRIVATE execution_request_adapter_host)
    if(MSVC)
        target_compile_options(system_scheduler_tests PRIVATE /W4)
    else()
        target_compile_options(system_scheduler_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME system_scheduler_tests COMMAND system_scheduler_tests)
    # Phase 22: reusable host-only diagnostics and scenario runner.
    add_library(system_diagnostics_host STATIC
        simulation/src/system_diagnostics.cpp simulation/src/system_scheduler.cpp
        simulation/src/peripheral_supervisor.cpp simulation/src/sensor_registry.cpp
        simulation/src/multi_motor_manager.cpp simulation/src/mock_motor_coordinator.cpp)
    target_include_directories(system_diagnostics_host PUBLIC simulation/include)
    target_link_libraries(system_diagnostics_host PUBLIC execution_request_adapter_host)
    add_executable(system_diagnostics_tests tests/test_system_diagnostics.cpp)
    target_link_libraries(system_diagnostics_tests PRIVATE system_diagnostics_host)
    add_executable(system_scenario_runner simulation/src/system_scenario_runner.cpp)
    target_link_libraries(system_scenario_runner PRIVATE system_diagnostics_host)
    foreach(target system_diagnostics_host system_diagnostics_tests system_scenario_runner)
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
        endif()
    endforeach()
    add_test(NAME system_diagnostics_tests COMMAND system_diagnostics_tests)
    foreach(scenario nominal timeout obstacle replay)
        add_test(NAME scenario_${scenario} COMMAND system_scenario_runner ${scenario})
    endforeach()
    # Phase 25: host-only wire protocol and loopback.
    add_executable(wire_protocol_tests simulation/src/wire_protocol.cpp tests/test_wire_protocol.cpp)
    target_link_libraries(wire_protocol_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(wire_protocol_tests PRIVATE /W4)
    else()
        target_compile_options(wire_protocol_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME wire_protocol_tests COMMAND wire_protocol_tests)
    add_executable(queued_transport_tests simulation/src/wire_protocol.cpp
        simulation/src/queued_transport.cpp tests/test_queued_transport.cpp)
    target_link_libraries(queued_transport_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(queued_transport_tests PRIVATE /W4)
    else()
        target_compile_options(queued_transport_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME queued_transport_tests COMMAND queued_transport_tests)
    add_executable(session_transport_tests simulation/src/wire_protocol.cpp
        simulation/src/session_transport.cpp tests/test_session_transport.cpp)
    target_link_libraries(session_transport_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(session_transport_tests PRIVATE /W4)
    else()
        target_compile_options(session_transport_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME session_transport_tests COMMAND session_transport_tests)
    add_executable(managed_session_tests simulation/src/wire_protocol.cpp
        simulation/src/session_transport.cpp simulation/src/managed_session.cpp
        tests/test_managed_session.cpp)
    target_link_libraries(managed_session_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(managed_session_tests PRIVATE /W4)
    else()
        target_compile_options(managed_session_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME managed_session_tests COMMAND managed_session_tests)
    # Offline protocol interoperability fixture; no device access.
    add_executable(protocol_reference simulation/src/wire_protocol.cpp
        simulation/src/protocol_reference.cpp)
    target_link_libraries(protocol_reference PRIVATE system_diagnostics_host)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_test(NAME protocol_cross_language COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_protocol_interop.py $<TARGET_FILE:protocol_reference>)
    add_test(NAME pc_offline_tests COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_pc_offline.py)
    add_executable(configured_system_tests
        simulation/src/system_configuration.cpp simulation/src/datagram_adapter.cpp
        simulation/src/wire_protocol.cpp tests/test_configured_system.cpp)
    target_link_libraries(configured_system_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(configured_system_tests PRIVATE /W4)
    else()
        target_compile_options(configured_system_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME configured_system_tests COMMAND configured_system_tests)
    # Phases 34–37: offline profile and compatibility planning only.
    add_executable(hardware_profile_tests
        firmware/motor_control/src/motor_profile.cpp
        simulation/src/hardware_profile_plan.cpp tests/test_hardware_profiles.cpp)
    target_include_directories(hardware_profile_tests PRIVATE simulation/include)
    target_link_libraries(hardware_profile_tests PRIVATE motor_control)
    if(MSVC)
        target_compile_options(hardware_profile_tests PRIVATE /W4)
    else()
        target_compile_options(hardware_profile_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME hardware_profile_tests COMMAND hardware_profile_tests)
    add_test(NAME offline_release_tests COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_offline_release.py)
    add_executable(pwm_model_tests firmware/motor_control/src/pwm_timing.cpp
        simulation/src/pwm_execution_model.cpp tests/test_pwm_model.cpp)
    target_link_libraries(pwm_model_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(pwm_model_tests PRIVATE /W4)
    else()
        target_compile_options(pwm_model_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME pwm_model_tests COMMAND pwm_model_tests)
    add_executable(pwm_review_tests firmware/motor_control/src/pwm_timing.cpp
        simulation/src/pwm_execution_model.cpp simulation/src/pwm_review_lifecycle.cpp
        tests/test_pwm_review.cpp)
    target_link_libraries(pwm_review_tests PRIVATE system_diagnostics_host)
    if(MSVC)
        target_compile_options(pwm_review_tests PRIVATE /W4)
    else()
        target_compile_options(pwm_review_tests PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
    endif()
    add_test(NAME pwm_review_tests COMMAND pwm_review_tests)
    add_executable(bench_control_tests
        firmware/application/src/bench_control.cpp tests/test_bench_control.cpp)
    target_link_libraries(bench_control_tests PRIVATE motor_control)
    add_test(NAME bench_control_tests COMMAND bench_control_tests)
    # Host-only end-to-end first rotation scenario; never linked into target firmware.
    add_executable(first_rotation_simulation_tests
        simulation/src/first_rotation_simulation.cpp
        tests/test_first_rotation_simulation.cpp)
    target_include_directories(first_rotation_simulation_tests PRIVATE simulation/include)
    target_link_libraries(first_rotation_simulation_tests PRIVATE hall_telemetry)
    add_test(NAME first_rotation_simulation_tests COMMAND first_rotation_simulation_tests)
    add_executable(motor_command_parser_tests tests/test_motor_command_parser.cpp)
    target_include_directories(motor_command_parser_tests PRIVATE firmware/communication/include)
    add_test(NAME motor_command_parser_tests COMMAND motor_command_parser_tests)
    add_executable(bench_console_tests tests/test_bench_console.cpp)
    target_include_directories(bench_console_tests PRIVATE firmware/target/stm32g474re/motor_run_test)
    add_test(NAME bench_console_tests COMMAND bench_console_tests)
    add_executable(feedback_loop_tests firmware/application/src/feedback_loop.cpp tests/test_feedback_loop.cpp)
    target_link_libraries(feedback_loop_tests PRIVATE motor_control)
    add_test(NAME feedback_loop_tests COMMAND feedback_loop_tests)
    add_executable(single_shunt_observation_tests tests/test_single_shunt_observation.cpp)
    target_link_libraries(single_shunt_observation_tests PRIVATE motor_control)
    add_test(NAME single_shunt_observation_tests COMMAND single_shunt_observation_tests)
    add_executable(adc_diagnostic_statistics_tests tests/test_adc_diagnostic_statistics.cpp)
    target_link_libraries(adc_diagnostic_statistics_tests PRIVATE motor_control)
    add_test(NAME adc_diagnostic_statistics_tests COMMAND adc_diagnostic_statistics_tests)
    add_executable(idle_adc_burst_tests tests/test_idle_adc_burst.cpp)
    target_link_libraries(idle_adc_burst_tests PRIVATE motor_control)
    add_test(NAME idle_adc_burst_tests COMMAND idle_adc_burst_tests)
    find_package(Threads REQUIRED)

    add_executable(motor_tests tests/test_control.cpp)
    target_link_libraries(motor_tests PRIVATE motor_control)
    add_test(NAME host_motor_tests COMMAND motor_tests)

    add_executable(hall_diagnostics_tests tests/test_hall_diagnostics.cpp)
    target_link_libraries(hall_diagnostics_tests PRIVATE hall_telemetry Threads::Threads)
    add_test(NAME hall_diagnostics_tests COMMAND hall_diagnostics_tests)

    add_executable(hall_speed_estimator_tests tests/test_hall_speed_estimator.cpp)
    target_link_libraries(hall_speed_estimator_tests PRIVATE motor_control)
    add_test(NAME hall_speed_estimator_tests COMMAND hall_speed_estimator_tests)

    add_executable(hall_speed_tracker_tests tests/test_hall_speed_tracker.cpp)
    target_link_libraries(hall_speed_tracker_tests PRIVATE motor_control)
    add_test(NAME hall_speed_tracker_tests COMMAND hall_speed_tracker_tests)

    add_executable(hall_velocity_path_tests tests/test_hall_velocity_path.cpp)
    target_link_libraries(hall_velocity_path_tests PRIVATE motor_control)
    add_test(NAME hall_velocity_path_tests COMMAND hall_velocity_path_tests)

    add_executable(motor_run_protocol_tests tests/test_motor_run_protocol.cpp)
    target_link_libraries(motor_run_protocol_tests PRIVATE hall_telemetry)
    add_test(NAME motor_run_protocol_tests COMMAND motor_run_protocol_tests)

    add_executable(six_step_current_controller_tests
        tests/test_six_step_current_controller.cpp)
    target_link_libraries(six_step_current_controller_tests PRIVATE motor_control)
    add_test(NAME six_step_current_controller_tests
        COMMAND six_step_current_controller_tests)

    add_executable(six_step_drive_tests tests/test_six_step_drive.cpp)
    target_link_libraries(six_step_drive_tests PRIVATE motor_control)
    add_test(NAME six_step_drive_tests COMMAND six_step_drive_tests)

    add_executable(motor_run_executor_tests tests/test_motor_run_executor.cpp)
    target_link_libraries(motor_run_executor_tests PRIVATE motor_control)
    add_test(NAME motor_run_executor_tests COMMAND motor_run_executor_tests)
endif()

# STM32 target builds are isolated under firmware/target/stm32g474re;
# never compile host mock code into a production hardware build.
