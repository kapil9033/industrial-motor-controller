#include "application/fault_manager.hpp"
namespace app {
void FaultManager::report(Fault fault) noexcept {
    if (fault != Fault::None) {
        mask_ |= static_cast<std::uint32_t>(fault);
    }
}
bool FaultManager::clear_all(bool safe, bool acknowledged) noexcept {
    if (!safe || !acknowledged) return false;
    mask_ = 0u;
    return true;
}
// TODO: Prevent races with ISRs in real firmware and test fault-clear conditions.
}
