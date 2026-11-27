#include "communication/hall_telemetry.hpp"
#include "motor_control/hall_decoder.hpp"

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

namespace {

void check(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

// Synthetic test-only order; it is not a measured motor sequence.
constexpr mc::HallDecoder::Sequence kSyntheticSequence{1U, 5U, 4U, 6U, 2U, 3U};

void test_forward_and_reverse_transitions()
{
    mc::HallDecoder decoder(kSyntheticSequence);
    check(decoder.mapping_valid(), "valid configurable mapping accepted");
    check(decoder.update(1U) == mc::HallUpdate::Baseline,
          "first valid state establishes baseline");
    check(decoder.update(5U) == mc::HallUpdate::Transition,
          "next mapped state is forward transition");
    check(decoder.snapshot().direction == mc::HallDirection::Forward,
          "forward direction reported");
    check(decoder.update(5U) == mc::HallUpdate::Unchanged,
          "repeated state is not counted as a transition");
    check(decoder.snapshot().direction == mc::HallDirection::Forward,
          "direction persists between transitions");
    check(decoder.update(1U) == mc::HallUpdate::Transition,
          "reverse mapped state is accepted");
    const mc::HallSnapshot reverse = decoder.snapshot();
    check(reverse.direction == mc::HallDirection::Reverse,
          "reverse direction reported");
    check(reverse.transition_count == 2U, "transition counter increments");
    check(reverse.error_count == 0U, "legal transitions do not report errors");
}

void test_wrap_and_custom_sequence()
{
    constexpr mc::HallDecoder::Sequence custom{2U, 6U, 4U, 5U, 1U, 3U};
    mc::HallDecoder decoder(custom);
    decoder.update(3U);
    check(decoder.update(2U) == mc::HallUpdate::Transition,
          "forward sequence wraps from last state to first");
    check(decoder.snapshot().direction == mc::HallDirection::Forward,
          "custom direction mapping is honored");
}

void test_invalid_states_and_resynchronization()
{
    mc::HallDecoder decoder(kSyntheticSequence);
    decoder.update(1U);
    check(decoder.update(0U) == mc::HallUpdate::InvalidState,
          "000 is invalid");
    check(decoder.update(7U) == mc::HallUpdate::InvalidState,
          "111 is invalid");
    check(!decoder.snapshot().valid, "invalid state clears state validity");
    check(decoder.update(3U) == mc::HallUpdate::Baseline,
          "valid state after invalid code establishes a new baseline");
    check(decoder.update(1U) == mc::HallUpdate::Transition,
          "transitions resume after baseline");
    check(decoder.snapshot().error_count == 2U,
          "each invalid state increments error count");
}

void test_missed_transitions_report_and_resynchronize()
{
    mc::HallDecoder decoder(kSyntheticSequence);
    decoder.update(1U);
    check(decoder.update(4U) == mc::HallUpdate::IllegalTransition,
          "skipped Hall states are reported as a missed transition");
    const mc::HallSnapshot illegal = decoder.snapshot();
    check(illegal.valid, "current code remains a valid Hall code");
    check(illegal.transition_count == 0U,
          "illegal transition is not counted as a legal transition");
    check(illegal.direction == mc::HallDirection::Unknown,
          "direction clears after illegal transition");
    check(illegal.error_count == 1U, "illegal transition increments errors");
    check(decoder.update(6U) == mc::HallUpdate::Transition,
          "decoder resynchronizes at the latest legal code");
}

void test_timeout_rebaseline_does_not_invent_transitions()
{
    mc::HallDecoder decoder(kSyntheticSequence);
    decoder.update(1U);
    check(decoder.update(5U) == mc::HallUpdate::Transition,
          "initial transition is counted");

    decoder.reset_baseline();
    check(decoder.snapshot().valid,
          "timeout reset preserves validity of the last sample");
    check(decoder.snapshot().direction == mc::HallDirection::Unknown,
          "timeout reset clears direction");
    check(decoder.update(4U) == mc::HallUpdate::Baseline,
          "first sample after timeout is a new baseline");
    check(decoder.snapshot().transition_count == 1U,
          "timeout rebaseline does not fabricate transitions");
    check(decoder.snapshot().error_count == 0U,
          "timeout rebaseline does not add an error");
    check(decoder.update(6U) == mc::HallUpdate::Transition,
          "normal transition tracking resumes after rebaseline");
}

void test_invalid_mapping()
{
    constexpr mc::HallDecoder::Sequence duplicate{1U, 5U, 4U, 6U, 2U, 2U};
    mc::HallDecoder decoder(duplicate);
    check(!decoder.mapping_valid(), "duplicate mapping rejected");
    check(decoder.update(1U) == mc::HallUpdate::InvalidState,
          "invalid mapping fails closed");
    check(!decoder.snapshot().valid, "invalid mapping never yields valid state");

    constexpr mc::HallDecoder::Sequence skipped_bit{1U, 2U, 4U, 6U, 5U, 3U};
    check(!mc::HallDecoder::is_valid_sequence(skipped_bit),
          "mapping with a multi-bit adjacent change is rejected");
}

void test_telemetry_format_and_bounds()
{
    const mc::HallSnapshot snapshot{
        5U, true, 12U, mc::HallDirection::Reverse, 3U
    };
    std::array<char, 128U> output{};
    const std::size_t length =
        communication::format_hall_telemetry(snapshot, output.data(), output.size());
    check(length != 0U, "telemetry formats into bounded buffer");
    check(std::string(output.data()) ==
              "HALL state=5 valid=1 transition_count=12 direction=reverse errors=3\r\n",
          "telemetry contains required fields");

    std::array<char, 8U> short_output{};
    check(communication::format_hall_telemetry(
              snapshot, short_output.data(), short_output.size()) == 0U,
          "short output buffer reports formatting failure");
    check(short_output[0] == '\0', "failed format does not expose partial frame");
}

void test_nonblocking_bounded_queue()
{
    communication::HallTelemetryQueue queue;
    const mc::HallSnapshot snapshot{
        2U, true, 5U, mc::HallDirection::Forward, 0U
    };
    std::uint32_t accepted = 0U;
    while (queue.try_publish(snapshot)) {
        ++accepted;
        check(accepted < 10U, "queue remains bounded");
    }
    check(accepted > 0U, "queue accepts frames before becoming full");
    check(queue.dropped_frames() == 1U, "full queue drops rather than blocks");

    std::string drained;
    char value = '\0';
    while (queue.try_pop(value)) {
        drained.push_back(value);
    }
    const std::string expected =
        "HALL state=2 valid=1 transition_count=5 direction=forward errors=0\r\n";
    std::string expected_all;
    for (std::uint32_t i = 0U; i < accepted; ++i) {
        expected_all += expected;
    }
    check(drained.size() <= communication::HallTelemetryQueue::capacity - 1U,
          "queue never exceeds its fixed capacity");
    check(drained.size() == accepted * expected.size(),
          "queue drops only whole frames");
    check(drained == expected_all, "queue preserves complete telemetry frames");
    check(!queue.try_pop(value), "empty queue reports immediately");

    check(queue.try_publish(snapshot), "queue accepts frames after space recovers");
    std::string recovered;
    while (queue.try_pop(value)) {
        recovered.push_back(value);
    }
    check(recovered == expected, "recovery publishes an intact new frame");
    check(queue.dropped_frames() == 1U,
          "successful recovery does not erase the overflow count");
}

void test_spsc_queue_concurrent_producer_and_consumer()
{
    communication::HallTelemetryQueue queue;
    constexpr std::uint32_t frame_count = 4000U;
    std::string expected;
    std::atomic<bool> producer_done{false};
    std::string received;
    std::thread consumer([&queue, &producer_done, &received] {
        char value = '\0';
        for (;;) {
            if (queue.try_pop(value)) {
                received.push_back(value);
            } else if (producer_done.load(std::memory_order_acquire)) {
                break;
            } else {
                std::this_thread::yield();
            }
        }
    });

    std::uint32_t rejected = 0U;
    std::thread producer([&queue, &producer_done, &expected, &rejected] {
        for (std::uint32_t i = 0U; i < frame_count; ++i) {
            const mc::HallSnapshot snapshot{
                static_cast<std::uint8_t>((i % 6U) + 1U),
                true,
                i,
                (i % 2U) == 0U ? mc::HallDirection::Forward : mc::HallDirection::Reverse,
                i / 2U
            };
            if (queue.try_publish(snapshot)) {
                std::array<char, 128U> frame{};
                const std::size_t length = communication::format_hall_telemetry(
                    snapshot, frame.data(), frame.size());
                if (length == 0U) {
                    std::abort();
                }
                expected.append(frame.data(), length);
            } else {
                ++rejected;
            }
        }
        producer_done.store(true, std::memory_order_release);
    });

    producer.join();
    consumer.join();
    check(!expected.empty(), "concurrent producer published complete frames");
    check(received == expected,
          "SPSC publication preserves accepted complete frames in order");
    check(queue.dropped_frames() == rejected,
          "concurrent overflow count matches rejected publish attempts");
}

} // namespace

int main()
{
    test_forward_and_reverse_transitions();
    test_wrap_and_custom_sequence();
    test_invalid_states_and_resynchronization();
    test_missed_transitions_report_and_resynchronize();
    test_timeout_rebaseline_does_not_invent_transitions();
    test_invalid_mapping();
    test_telemetry_format_and_bounds();
    test_nonblocking_bounded_queue();
    test_spsc_queue_concurrent_producer_and_consumer();
    std::cout << "PASS: Hall decoder and telemetry tests\n";
}
