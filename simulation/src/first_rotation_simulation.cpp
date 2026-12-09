#include "first_rotation_simulation.hpp"
#include "motor_control/finite.hpp"

namespace simulation {
FirstRotationSimulation::FirstRotationSimulation(mc::HallDecoder::Sequence sequence,
    const mc::CommutationTable& table, FirstRotationConfig config) noexcept
    : config_(config),drive_(sequence),executor_(drive_,output_,trip_)
{
    // Reject missing limits before accepting any simulated run request.
    configured_=mc::SixStepCommutator::is_valid_pwm(config.pwm) &&
        config.pwm.duty_cycle>0 && mc::is_finite(config.current_limit_a) &&
        config.current_limit_a>0 && config.feedback_timeout_us>0 &&
        config.hall_timeout_us>0 && config.command_timeout_us>0 &&
        config.run_timeout_us>0 && executor_.configure_commutation(table) &&
        executor_.set_pwm(config.pwm);
}
void FirstRotationSimulation::tick(const FirstRotationInput& in) noexcept
{
    // A clock regression makes timeout calculations unreliable.
    if (seen_ && in.now_us<last_now_) {
        executor_.report_fault(app::Fault::FeedbackStale);return;
    }
    // Check the previous edge age before accepting a new edge: a late edge
    // must not erase a missed feedback deadline.
    if (output_.active && in.now_us-last_edge_>=config_.hall_timeout_us) {
        executor_.report_fault(app::Fault::FeedbackStale);return;
    }
    if (!seen_ || in.hall!=last_hall_) last_edge_=in.now_us;
    seen_=true;last_now_=in.now_us;last_hall_=in.hall;
    trip_.active=in.hardware_trip;
    if (!executor_.poll_hardware_fault()) return;
    if (output_.active) {
        // Check feedback before sending another simulated phase command.
        if (!in.current_valid || !mc::is_finite(in.current_a) ||
            in.current_a<0 || in.current_timestamp_us>in.now_us ||
            in.now_us-in.current_timestamp_us>=config_.feedback_timeout_us ||
            in.now_us-last_edge_>=config_.hall_timeout_us) {
            executor_.report_fault(app::Fault::FeedbackStale);return;
        }
        if (in.current_a>=config_.current_limit_a) {
            executor_.report_fault(app::Fault::OverCurrent);return;
        }
        if (in.now_us-last_command_>=config_.command_timeout_us ||
            in.now_us-started_>=config_.run_timeout_us) {
            executor_.report_fault(app::Fault::CommTimeout);return;
        }
    }
    // A stationary rotor still supplies a valid initial Hall sector.
    executor_.sample_hall(in.hall);
}
CommandResult FirstRotationSimulation::receive(char byte,const FirstRotationInput& in) noexcept
{
    tick(in);
    switch(parser_.feed(byte)) {
    case communication::MotorCommand::None:return CommandResult::None;
    case communication::MotorCommand::Stop:
        return executor_.disable()?CommandResult::Stopped:CommandResult::Rejected;
    case communication::MotorCommand::Status:
        last_command_=in.now_us;return CommandResult::Status;
    case communication::MotorCommand::Invalid:
        executor_.report_fault(app::Fault::CommTimeout);return CommandResult::Rejected;
    case communication::MotorCommand::Start:
        if (output_.active) return CommandResult::Rejected; // No timeout extension by repeat START.
        if (!configured_ || drive_.has_fault() || !in.current_valid ||
            !mc::is_finite(in.current_a) || in.current_a<0 ||
            in.current_a>=config_.current_limit_a ||
            in.current_timestamp_us>in.now_us ||
            in.now_us-in.current_timestamp_us>=config_.feedback_timeout_us)
            return CommandResult::Rejected;
        // These assertions belong exclusively to the RAM-only test fixture.
        // They are not hardware qualification and cannot reach an STM32 adapter.
        if (!executor_.arm_motor_run({true,true,true,true,true,true,true,true,true,true}) ||
            !executor_.start(true,true,true)) return CommandResult::Rejected;
        started_=last_command_=last_edge_=in.now_us;
        return CommandResult::Started;
    }
    return CommandResult::Rejected;
}
FirstRotationStatus FirstRotationSimulation::status() const noexcept
{
    return {output_.active,drive_.has_fault(),output_.pattern,output_.pwm,output_.writes};
}
}
