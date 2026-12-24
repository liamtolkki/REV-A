#include "reva/Simulation.h"

#include <limits>

namespace reva
{
bool validShellPlan(const ShellPlan& plan) noexcept
{
    return plan.x % 100 == 0 && plan.y % 100 == 0 && plan.quarterTurns < 4 &&
        plan.width >= 200 && plan.width <= 400 && plan.width % 100 == 0 &&
        plan.depth >= 200 && plan.depth <= 400 && plan.depth % 100 == 0 &&
        plan.height >= 200 && plan.height <= 300 && plan.height % 100 == 0;
}

Quantity shellWoodCost(const ShellPlan& plan) noexcept
{
    if (!validShellPlan(plan)) return 0;
    // Experimental whole-unit budget, one wood per begun three metres of summed dimensions.
    return (plan.width + plan.depth + plan.height + 299) / 300;
}

std::int32_t shellHalfX(const ShellPlan& plan) noexcept
{
    return (plan.quarterTurns % 2 == 0 ? plan.depth : plan.width) / 2;
}

std::int32_t shellHalfY(const ShellPlan& plan) noexcept
{
    return (plan.quarterTurns % 2 == 0 ? plan.width : plan.depth) / 2;
}

bool shellsOverlap(const ShellPlan& a, const ShellPlan& b) noexcept
{
    const auto dx = static_cast<std::int64_t>(a.x) - b.x;
    const auto dy = static_cast<std::int64_t>(a.y) - b.y;
    const auto x = static_cast<std::int64_t>(shellHalfX(a)) + shellHalfX(b);
    const auto y = static_cast<std::int64_t>(shellHalfY(a)) + shellHalfY(b);
    return dx > -x && dx < x && dy > -y && dy < y;
}

PlacementStatus Simulation::checkShell(const ShellPlan& plan, bool siteClear, BuildFunding funding) const noexcept
{
    if (!validShellPlan(plan)) return PlacementStatus::InvalidPlan;
    if (!siteClear) return PlacementStatus::Obstructed;
    for (const auto& [id, shell] : state_.shells)
    {
        if (shellsOverlap(plan, shell.plan)) return PlacementStatus::Obstructed;
    }
    if (funding == BuildFunding::Materials && state_.available.count(Item::Wood) < shellWoodCost(plan)) return PlacementStatus::MissingWood;
    if (!state_.shells.empty() && state_.shells.rbegin()->first == std::numeric_limits<BuildingId>::max())
        return PlacementStatus::IdExhausted;
    return PlacementStatus::Ready;
}

PlacementResult Simulation::placeShell(const ShellPlan& plan, bool siteClear, BuildFunding funding)
{
    const auto status = checkShell(plan, siteClear, funding);
    if (status != PlacementStatus::Ready) return {status};
    const BuildingId id = state_.shells.empty() ? 1 : state_.shells.rbegin()->first + 1;
    const Quantity cost = funding == BuildFunding::Debug ? 0 : shellWoodCost(plan);
    auto next = state_.available;
    if (cost > 0 && !next.remove({Item::Wood, cost})) return {PlacementStatus::MissingWood};
    state_.shells.emplace(id, Shell{plan, cost});
    state_.available = next;
    return {PlacementStatus::Placed, id};
}
}
