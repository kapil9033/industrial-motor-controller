#include "application/motor_run_command.hpp"
#include "application/motor_run_configuration.hpp"
#include "communication/motor_run_protocol.hpp"

#include <cstdlib>
#include <iostream>

namespace {

void check(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void test_protocol_parsing()
{
    using communication::MotorRunProtocolError;

    const auto start = communication::parse_motor_run_command("START\r\n", 800U);
    check(start.accepted() &&
              start.command.type == app::MotorRunCommandType::Start,
          "START parses as an explicit start request");

    const auto stop = communication::parse_motor_run_command("STOP", 800U);
    check(stop.accepted() &&
              stop.command.type == app::MotorRunCommandType::Stop,
          "STOP parses without a configured speed limit");

    const auto clear_fault =
        communication::parse_motor_run_command("CLEAR_FAULT", 0U);
    check(clear_fault.accepted() &&
              clear_fault.command.type == app::MotorRunCommandType::ClearFault,
          "CLEAR_FAULT parses without bypassing the guarded clear API");

    const auto speed =
        communication::parse_motor_run_command("SPEED_RPM 500\n", 500U);
    check(speed.accepted() &&
              speed.command.type == app::MotorRunCommandType::SetSpeedRpm &&
              speed.command.speed_rpm == 500U,
          "speed command accepts an integer at the configured ceiling");

    check(communication::parse_motor_run_command("SPEED_RPM 501", 500U).error ==
              MotorRunProtocolError::SpeedOutOfRange,
          "speed above configured ceiling is rejected");
    check(communication::parse_motor_run_command("SPEED_RPM 500", 0U).error ==
              MotorRunProtocolError::SpeedLimitUnconfigured,
          "speed command is rejected while limit is unconfigured");
    check(communication::parse_motor_run_command("SPEED_RPM 0", 500U).error ==
              MotorRunProtocolError::InvalidSyntax,
          "zero speed uses STOP rather than a speed command");
    check(communication::parse_motor_run_command("SPEED_RPM 5.5", 500U).error ==
              MotorRunProtocolError::InvalidSyntax,
          "non-integer speed syntax is rejected");
    check(communication::parse_motor_run_command("RUN", 500U).error ==
              MotorRunProtocolError::UnknownCommand,
          "unknown command is rejected");
}

void test_request_state_fails_closed()
{
    app::MotorRunRequestState request;
    check(!request.start_requested() && request.speed_setpoint_rpm() == 0U &&
              !request.fault_latched(),
          "request state starts stopped with no setpoint");
    check(!request.apply({app::MotorRunCommandType::Start, 0U}, 500U),
          "START without a setpoint is rejected");
    check(request.apply({app::MotorRunCommandType::SetSpeedRpm, 500U}, 500U) &&
              !request.start_requested(),
          "setting speed does not automatically start the motor");
    check(request.apply({app::MotorRunCommandType::Start, 0U}, 500U) &&
              request.start_requested(),
          "START requires the separately configured setpoint");

    request.latch_fault();
    check(request.fault_latched() && !request.start_requested() &&
              request.speed_setpoint_rpm() == 0U,
          "fault latches and clears run request and speed setpoint");
    check(!request.apply({app::MotorRunCommandType::Start, 0U}, 500U),
          "latched fault blocks START");
    check(!request.acknowledge_fault(false, true) &&
              !request.acknowledge_fault(true, false),
          "fault clear requires normal hardware and operator acknowledgement");
    check(request.acknowledge_fault(true, true) &&
              !request.start_requested() && !request.fault_latched(),
          "acknowledged clear remains stopped");
    check(request.apply({app::MotorRunCommandType::Stop, 0U}, 0U),
          "STOP is accepted even when limits are unconfigured");
}

void test_default_configuration_is_incomplete()
{
    const app::StagedMotorRunConfiguration configuration{};
    check(configuration.complete_for(app::MotorControlStage::ObserveOnly),
          "observe-only stage needs no motor-output parameters");
    check(!configuration.complete_for(app::MotorControlStage::HallBringUp) &&
              !configuration.complete_for(app::MotorControlStage::CurrentLoop) &&
              !configuration.complete_for(app::MotorControlStage::SpeedLoop),
          "unverified ADC, trip, inhibit and limits block actuation stages");
    check(configuration.limits.max_bus_voltage_v == 12.0F &&
              configuration.limits.supply_current_continuous_a == 0.5F &&
              configuration.limits.supply_current_transient_a == 1.0F &&
              !configuration.limits.complete(),
          "reported supply caps are recorded but incomplete phase limits block use");

    app::MotorRunTimeouts timeouts{1000U, 0U, 500U};
    check(!timeouts.complete(),
          "missing current-feedback timeout blocks a complete run config");
    timeouts.current_feedback_timeout_us = 100U;
    check(timeouts.complete(),
          "Hall, current-feedback and command timeouts are all required");
}

app::StagedMotorRunConfiguration synthetic_complete_configuration()
{
    app::StagedMotorRunConfiguration configuration{};
    configuration.stage = app::MotorControlStage::CurrentLoop;
    configuration.current_sense.topology =
        app::CurrentSenseTopology::SingleShunt;
    configuration.current_sense.phase_channels[0] = {
        {1U, 1U, app::GpioPort::A, 0U, true, true},
        2048.0F,
        0.01F,
        10.0F,
        true};
    configuration.current_sense.adc_resolution_bits = 12U;
    configuration.current_sense.adc_reference_v = 3.3F;
    configuration.current_sense.pwm_sample_period_us = 50U;
    configuration.current_sense.sample_delay_ns = 100U;
    configuration.current_sense.sample_window_cycles = 8U;
    configuration.current_sense.pwm_sample_trigger_verified = true;
    configuration.current_sense.single_shunt_reconstruction_verified = true;
    configuration.overcurrent_trip = {
        app::GpioPort::A, 1U, app::TripPolarity::ActiveLow,
        0.8F, true, true, true};
    configuration.independent_inhibit = {true, true, true};
    configuration.limits.supply_transient_duration_ms = 100U;
    configuration.limits.phase_current_continuous_a = 0.5F;
    configuration.limits.phase_current_transient_a = 0.8F;
    configuration.limits.max_duty_fraction = 0.05F;
    configuration.limits.max_speed_rpm = 500.0F;
    configuration.limits.max_acceleration_rpm_per_s = 100.0F;
    configuration.limits.max_run_duration_ms = 1000U;
    configuration.current_loop = {
        0.02F, 0.001F, 0.5F, 0.05F, 50U, true};
    configuration.timeouts = {100000U, 100000U, 1000U};
    configuration.commutation_table_qualified = true;
    configuration.hall_mapping_verified = true;
    configuration.bus_voltage_monitor_verified = true;
    configuration.timer_break_verified = true;
    configuration.mechanical_guard_verified = true;
    return configuration;
}

void test_configuration_stage_gates()
{
    auto configuration = synthetic_complete_configuration();
    configuration.stage = app::MotorControlStage::ObserveOnly;
    check(!configuration.complete_for(app::MotorControlStage::HallBringUp),
          "configuration cannot claim a stage above its selected stage");

    configuration.stage = app::MotorControlStage::CurrentLoop;
    check(configuration.complete_for(app::MotorControlStage::HallBringUp) &&
              configuration.complete_for(app::MotorControlStage::CurrentLoop),
          "verified synthetic config satisfies its selected lower stages");
    configuration.stage = app::MotorControlStage::SpeedLoop;
    check(!configuration.complete_for(app::MotorControlStage::SpeedLoop),
          "speed stage requires separate speed-loop parameters");
}

} // namespace

int main()
{
    test_protocol_parsing();
    test_request_state_fails_closed();
    test_default_configuration_is_incomplete();
    test_configuration_stage_gates();
    std::cout << "PASS: motor-run protocol and configuration tests\n";
}
