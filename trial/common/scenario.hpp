#pragma once

#include <simant/engine.hpp>
#include <span>
#include <string_view>

namespace trial {

enum class Moment { start, pinned, refused, gone, long_text, focus };
inline constexpr Moment moments[]{Moment::start, Moment::pinned, Moment::refused,
                                  Moment::gone, Moment::long_text, Moment::focus};
std::string_view name(Moment);
std::uint32_t step_of(Moment);
inline constexpr std::uint32_t selection_step = 3930;

struct Pin {
    simant::Individual last;
    std::vector<simant::Transition> recent; // oldest first, at most eight
    bool gone{};
    simant::Cause cause{};
    std::optional<simant::DeathCause> death;
};

class Session {
public:
    Session();
    const simant::Engine& engine() const { return game_; }
    std::uint32_t step() const { return step_; }
    std::span<const simant::Transition> transitions() const { return changes_; }
    std::span<const simant::HistoryPoint> history() const { return history_; }
    const std::optional<Pin>& pinned() const { return pin_; }

    void advance(); // one scripted step
    void run_to(std::uint32_t step);
    void pin(simant::IndividualId);
    void unpin() { pin_.reset(); }
    simant::Admission apply(const simant::Command&); // interactive orders

private:
    void drain();
    simant::Engine game_;
    std::uint32_t step_{};
    std::vector<simant::Transition> changes_;
    std::vector<simant::HistoryPoint> history_;
    std::optional<Pin> pin_;
};

simant::Individual worker(const Session&); // only at selection_step
Session at(Moment); // fresh, including selection and subsequent tracking

} // namespace trial
