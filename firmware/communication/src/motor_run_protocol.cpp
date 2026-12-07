#include "communication/motor_run_protocol.hpp"

namespace communication {
namespace {

std::string_view trim_line_ending(std::string_view line) noexcept
{
    while (!line.empty() &&
           (line.back() == '\r' || line.back() == '\n' ||
            line.back() == ' ' || line.back() == '\t')) {
        line.remove_suffix(1U);
    }
    while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) {
        line.remove_prefix(1U);
    }
    return line;
}

bool parse_unsigned(std::string_view text, std::uint32_t& value) noexcept
{
    if (text.empty()) {
        return false;
    }

    std::uint32_t parsed = 0U;
    for (const char digit : text) {
        if (digit < '0' || digit > '9') {
            return false;
        }
        const std::uint32_t numeric =
            static_cast<std::uint32_t>(digit - '0');
        if (parsed > (UINT32_MAX - numeric) / 10U) {
            return false;
        }
        parsed = parsed * 10U + numeric;
    }
    value = parsed;
    return true;
}

} // namespace

MotorRunParseResult parse_motor_run_command(
    std::string_view line, std::uint32_t max_speed_rpm) noexcept
{
    line = trim_line_ending(line);
    if (line.empty()) {
        return {{}, MotorRunProtocolError::EmptyLine};
    }
    if (line == "START") {
        return {{app::MotorRunCommandType::Start, 0U},
                MotorRunProtocolError::None};
    }
    if (line == "STOP") {
        return {{app::MotorRunCommandType::Stop, 0U},
                MotorRunProtocolError::None};
    }
    if (line == "CLEAR_FAULT") {
        return {{app::MotorRunCommandType::ClearFault, 0U},
                MotorRunProtocolError::None};
    }
    if (line.size() <= 10U || line.substr(0U, 10U) != "SPEED_RPM ") {
        return {{}, MotorRunProtocolError::UnknownCommand};
    }
    if (max_speed_rpm == 0U) {
        return {{}, MotorRunProtocolError::SpeedLimitUnconfigured};
    }

    std::uint32_t speed_rpm = 0U;
    if (!parse_unsigned(line.substr(10U), speed_rpm) || speed_rpm == 0U) {
        return {{}, MotorRunProtocolError::InvalidSyntax};
    }
    if (speed_rpm > max_speed_rpm) {
        return {{}, MotorRunProtocolError::SpeedOutOfRange};
    }
    return {{app::MotorRunCommandType::SetSpeedRpm, speed_rpm},
            MotorRunProtocolError::None};
}

} // namespace communication
