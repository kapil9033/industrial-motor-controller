#pragma once

#include "application/motor_run_command.hpp"

#include <cstdint>
#include <string_view>

namespace communication {

enum class MotorRunProtocolError : std::uint8_t {
    None,
    EmptyLine,
    UnknownCommand,
    InvalidSyntax,
    SpeedLimitUnconfigured,
    SpeedOutOfRange
};

struct MotorRunParseResult final {
    app::MotorRunCommand command{};
    MotorRunProtocolError error{MotorRunProtocolError::None};

    bool accepted() const noexcept
    {
        return error == MotorRunProtocolError::None;
    }
};

MotorRunParseResult parse_motor_run_command(
    std::string_view line, std::uint32_t max_speed_rpm) noexcept;

} // namespace communication
