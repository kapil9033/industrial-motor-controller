#pragma once
#include "system_scheduler.hpp"
#include <array>
#include <ostream>

namespace app::simulation {

enum class EventKind { Initialize, Command, Sensor, Poll, ExplicitStop };
struct DiagnosticEvent {
    EventKind kind{};
    std::uint64_t tick{};
    std::uint16_t source{};
    std::uint8_t motor{};
    std::uint64_t sequence{};
    std::optional<SchedulerResult> scheduler{};
    std::optional<SensorResult> sensor{};
    std::optional<RequestReason> request_reason{};
    std::optional<motor_backend_result_t> pre_status{};
    std::optional<motor_backend_result_t> post_status{};
    std::optional<SimulationInhibit> inhibit{};
    std::optional<motor_backend_result_t> apply{};
    std::optional<motor_backend_result_t> disable{};
    bool confirmed{};
    bool stopped{};
    std::optional<StopReport> stop{};
};

// Bounded chronological trace, drop newest on full and count losses.
class EventLog final {
public:
    static constexpr std::size_t capacity = 128;
    void append(const DiagnosticEvent& event) noexcept;
    std::size_t size() const noexcept { return size_; }
    std::size_t dropped() const noexcept { return dropped_; }
    const DiagnosticEvent* at(std::size_t index) const noexcept;
    void write_csv(std::ostream& out) const;
private:
    std::array<DiagnosticEvent,capacity> events_{};
    std::size_t size_{}, dropped_{};
};

// Owns scheduler, logs each delivered event without changing its decisions.
class ObservedSystem final {
public:
    explicit ObservedSystem(StopPolicy p) noexcept : scheduler_(p) {}
    SensorResult add_sensor(SensorConfig c) noexcept { return scheduler_.add_sensor(c); }
    SchedulerResult add_motor(CommandBinding b) noexcept { return scheduler_.add_motor(b); }
    SchedulerResult initialize() noexcept;
    SensorResult ingest(const SensorObservation& sample,std::uint64_t now) noexcept;
    SchedulerResult poll(std::uint64_t now) noexcept;
    SchedulerCycle submit(const CommandEnvelope& cmd,std::uint64_t now) noexcept;
    StopReport stop_all(std::uint64_t now) noexcept;
    const EventLog& log() const noexcept { return log_; }
    bool stopped() const noexcept { return scheduler_.stopped(); }
private:
    void record(DiagnosticEvent event,bool was_stopped) noexcept;
    SystemScheduler scheduler_;
    EventLog log_{};
};

} // namespace app::simulation
