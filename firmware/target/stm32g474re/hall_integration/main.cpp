#include "communication/hall_telemetry.hpp"
#include "motor_control/hall_decoder.hpp"

namespace {

constexpr mc::HallDecoder::Sequence kNoHardwareMapping{};

mc::HallDecoder decoder{kNoHardwareMapping};
communication::HallTelemetryQueue telemetry_queue;

}

int main()
{
    decoder.update(0U);
    telemetry_queue.try_publish(decoder.snapshot());

    char discarded = '\0';
    telemetry_queue.try_pop(discarded);

    for (;;) {
    }
}
