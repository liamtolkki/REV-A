#include "reva/SimulationClock.h"

namespace reva
{
bool SimulationClock::advance(Duration delta) noexcept
{
    if (delta < Duration::zero() || delta > Duration::max() - elapsed_)
    {
        return false;
    }

    elapsed_ += delta;
    return true;
}
}
