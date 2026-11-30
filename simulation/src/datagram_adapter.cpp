#include "datagram_adapter.hpp"
namespace app::simulation {
AdapterOutcome DatagramAdapter::receive(const std::uint8_t* bytes,std::size_t count,
                                       const LocalCommandContext& local,std::uint64_t now) noexcept
{
    AdapterOutcome result{};
    if(system_.result()!=ConfigResult::Ok) return result;
    wire::Command command{};
    result.wire_result=wire::decode_session(bytes,count,command);
    if(result.wire_result!=wire::WireResult::Ok) {
        (void)system_.poll(now);
        result.result=AdapterResult::Malformed;
        return result;
    }
    auto snapshot=local.snapshot;
    snapshot.duty=static_cast<float>(command.duty_permille)/1000.0F;
    result.cycle=system_.submit({command.address,command.source,command.epoch,
        command.sequence,command.issued,snapshot,local.authorized && command.enable},now);
    result.result=result.cycle->result==SchedulerResult::Ok
        ? AdapterResult::Accepted : AdapterResult::Rejected;
    return result;
}
}
