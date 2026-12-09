#pragma once
#include <cstddef>
#include <cstdint>

namespace communication {
enum class MotorCommand : std::uint8_t { None, Start, Stop, Status, Invalid };

// Bounded, exact uppercase ASCII lines. No allocation or partial commands.
class MotorCommandParser final {
public:
    MotorCommand feed(char c) noexcept {
        if (c=='\r' || c=='\n') {
            if (discard_) { reset(); return MotorCommand::Invalid; }
            if (!size_) return MotorCommand::None;
            const auto result=equals("START") ? MotorCommand::Start :
                equals("STOP") ? MotorCommand::Stop :
                equals("STATUS") ? MotorCommand::Status : MotorCommand::Invalid;
            reset();
            return result;
        }
        if (discard_) return MotorCommand::None;
        if (c<'A' || c>'Z' || size_==sizeof(buffer_)) {
            discard_=true;
            return MotorCommand::None;
        }
        buffer_[size_++]=c;
        return MotorCommand::None;
    }
    void discard_line() noexcept { discard_=true; size_=0; }
private:
    bool equals(const char* word) const noexcept {
        std::size_t i=0;
        while (i<size_ && word[i]!='\0' && word[i]==buffer_[i]) ++i;
        return i==size_ && word[i]=='\0';
    }
    void reset() noexcept { size_=0; discard_=false; }
    char buffer_[16]{};
    std::size_t size_{0};
    bool discard_{false};
};
} // namespace communication
