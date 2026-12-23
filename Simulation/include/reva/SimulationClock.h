#pragma once

#include <chrono>

namespace reva
{
class SimulationClock
{
public:
    using Duration = std::chrono::milliseconds;

    [[nodiscard]] Duration elapsed() const noexcept { return elapsed_; }
    bool operator==(const SimulationClock&) const = default;

    // Reject negative or unrepresentable advances without changing the clock.
    [[nodiscard]] bool advance(Duration delta) noexcept;

private:
    Duration elapsed_{};
};
}
