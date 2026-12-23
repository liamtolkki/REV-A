#include "reva/SimulationClock.h"

#include <iostream>

using namespace std::chrono_literals;
using reva::SimulationClock;

int main()
{
    SimulationClock clock;
    if (clock.elapsed() != 0ms || !clock.advance(0ms) || clock.elapsed() != 0ms)
    {
        std::cerr << "A new clock must start at zero and accept a zero step.\n";
        return 1;
    }

    SimulationClock split;
    if (!clock.advance(1s) || !split.advance(16ms) || !split.advance(17ms)
        || !split.advance(967ms) || split.elapsed() != clock.elapsed() || clock.elapsed() != 1s)
    {
        std::cerr << "Equal total durations must give the same elapsed time.\n";
        return 1;
    }

    if (clock.advance(-1ms) || clock.elapsed() != 1s)
    {
        std::cerr << "Negative time must be rejected without changing state.\n";
        return 1;
    }

    constexpr auto limit = SimulationClock::Duration::max();
    if (!clock.advance(limit - 1s) || clock.elapsed() != limit
        || clock.advance(1ms) || clock.elapsed() != limit)
    {
        std::cerr << "The clock must reach its upper limit without wrapping.\n";
        return 1;
    }
}
