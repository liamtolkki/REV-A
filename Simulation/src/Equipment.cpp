#include "reva/Simulation.h"

#include <algorithm>
#include <limits>
#include <set>

namespace reva
{
namespace
{
constexpr EquipmentSpec Specs[] = {
    {"Workbench", 100, 60, 100, 100, 1, {{{"Input", {0,-50}, 70, 3}, {"Output", {0,50}, 70, 1}}}},
    {"Hand press", 80, 80, 140, 100, 1, {{{"Input", {0,-40}, 65, 3}, {"Output", {0,40}, 65, 1}}}},
    {"Storage rack", 100, 50, 160, 100, 1, {{{"Load", {25,-30}, 70, 0}, {"Unload", {25,30}, 70, 0}}}}
};
constexpr std::int64_t AccessRadius = 36;

Rect transformedRect(const EquipmentPlan& plan, Rect local) noexcept
{
    const Point2 a = rotateQuarter({local.minX, local.minY}, plan.quarterTurns);
    const Point2 b = rotateQuarter({local.maxX, local.maxY}, plan.quarterTurns);
    return {plan.x+std::min(a.x,b.x), plan.y+std::min(a.y,b.y), plan.x+std::max(a.x,b.x), plan.y+std::max(a.y,b.y)};
}

bool overlaps(Rect a, Rect b) noexcept
{
    return a.minX < b.maxX && a.maxX > b.minX && a.minY < b.maxY && a.maxY > b.minY;
}

bool contains(Rect outer, Rect inner) noexcept
{
    return outer.minX <= inner.minX && outer.minY <= inner.minY && outer.maxX >= inner.maxX && outer.maxY >= inner.maxY;
}

bool contains(Rect rect, Point2 point) noexcept
{
    return point.x >= rect.minX && point.x <= rect.maxX && point.y >= rect.minY && point.y <= rect.maxY;
}

Rect inset(Rect rect, std::int64_t amount) noexcept
{
    return {rect.minX+amount, rect.minY+amount, rect.maxX-amount, rect.maxY-amount};
}

EquipmentStatus checkLayout(const ShellPlan& shell, const std::vector<EquipmentPlan>& plans)
{
    const Rect interior{-shell.depth/2+ShellWallCm, -shell.width/2+ShellWallCm,
        shell.depth/2-ShellWallCm, shell.width/2-ShellWallCm};
    const Rect entry{shell.depth/2-100, -ShellDoorCm/2, shell.depth/2-ShellWallCm, ShellDoorCm/2};
    std::vector<Rect> bodies, services;
    for (const auto& plan : plans)
    {
        const auto* spec = equipmentSpec(plan.kind);
        if (!spec || plan.quarterTurns >= 4 || plan.x % EquipmentGridCm || plan.y % EquipmentGridCm)
            return EquipmentStatus::InvalidPlan;
        const Rect body = equipmentFootprint(plan), service = equipmentServiceArea(plan);
        if (!contains(interior, body) || spec->height > shell.height - 2*ShellSlabCm)
            return EquipmentStatus::Obstructed;
        if (!contains(interior, service) || overlaps(entry, body)) return EquipmentStatus::AccessBlocked;
        for (std::size_t i = 0; i < bodies.size(); ++i)
        {
            if (overlaps(body, bodies[i])) return EquipmentStatus::Obstructed;
            if (overlaps(body, services[i]) || overlaps(service, bodies[i])) return EquipmentStatus::AccessBlocked;
        }
        bodies.push_back(body);
        services.push_back(service);
    }
    if (plans.empty()) return EquipmentStatus::Ready;

    // A 25 cm grid of capsule centres connects the door to each service area.
    const Rect walkable = inset(interior, AccessRadius);
    const auto free = [&](Point2 point)
    {
        if (!contains(walkable, point)) return false;
        return std::none_of(bodies.begin(), bodies.end(), [&](Rect body) { return contains(inset(body, -AccessRadius), point); });
    };
    const Point2 start{shell.depth/2-50, 0};
    if (!free(start)) return EquipmentStatus::AccessBlocked;
    std::vector<Point2> queue{start};
    std::set<std::pair<std::int64_t, std::int64_t>> visited{{start.x,start.y}};
    for (std::size_t index = 0; index < queue.size(); ++index)
    {
        const Point2 here = queue[index];
        for (const Point2 step : {Point2{EquipmentGridCm,0}, Point2{-EquipmentGridCm,0},
            Point2{0,EquipmentGridCm}, Point2{0,-EquipmentGridCm}})
        {
            const Point2 next{here.x+step.x, here.y+step.y};
            if (free(next) && visited.emplace(next.x,next.y).second) queue.push_back(next);
        }
    }
    for (const Rect service : services)
    {
        if (std::none_of(queue.begin(), queue.end(), [&](Point2 point) { return contains(service, point); }))
            return EquipmentStatus::AccessBlocked;
    }
    return EquipmentStatus::Ready;
}
}

const EquipmentSpec* equipmentSpec(EquipmentKind kind) noexcept
{
    return kind < EquipmentKind::Count ? &Specs[static_cast<std::size_t>(kind)] : nullptr;
}

Point2 rotateQuarter(Point2 point, std::uint8_t turns) noexcept
{
    switch (turns % 4)
    {
    case 1: return {-point.y,point.x};
    case 2: return {-point.x,-point.y};
    case 3: return {point.y,-point.x};
    default: return point;
    }
}

Rect equipmentFootprint(const EquipmentPlan& plan) noexcept
{
    const auto* spec = equipmentSpec(plan.kind);
    if (!spec) return {};
    return transformedRect(plan, {-spec->depth/2,-spec->width/2,spec->depth/2,spec->width/2});
}

Rect equipmentServiceArea(const EquipmentPlan& plan) noexcept
{
    const auto* spec = equipmentSpec(plan.kind);
    if (!spec) return {};
    const auto halfWidth = std::max(spec->width,100)/2;
    return transformedRect(plan, {spec->depth/2,-halfWidth,spec->depth/2+spec->serviceDepth,halfWidth});
}

EquipmentStatus Simulation::checkEquipment(const EquipmentPlan& plan, bool siteClear, BuildFunding funding, EquipmentId moving) const
{
    const auto* spec = equipmentSpec(plan.kind);
    if (!spec || plan.quarterTurns >= 4 || plan.x % EquipmentGridCm || plan.y % EquipmentGridCm) return EquipmentStatus::InvalidPlan;
    const auto shell = state_.shells.find(plan.building);
    if (shell == state_.shells.end()) return EquipmentStatus::NeedsShell;
    if (moving)
    {
        const auto found = state_.equipment.find(moving);
        if (found == state_.equipment.end()) return EquipmentStatus::UnknownEquipment;
        if (found->second.plan.kind != plan.kind) return EquipmentStatus::InvalidPlan;
    }
    if (!siteClear) return EquipmentStatus::Obstructed;
    std::vector<EquipmentPlan> plans;
    for (const auto& [id, unit] : state_.equipment)
    {
        if (id != moving && unit.plan.building == plan.building) plans.push_back(unit.plan);
    }
    plans.push_back(plan);
    const auto status = checkLayout(shell->second.plan, plans);
    if (status != EquipmentStatus::Ready) return status;
    if (!moving && funding == BuildFunding::Materials && state_.available.count(Item::Wood) < spec->woodCost)
        return EquipmentStatus::MissingWood;
    if (!moving && state_.lastEquipmentId == std::numeric_limits<EquipmentId>::max()) return EquipmentStatus::IdExhausted;
    return EquipmentStatus::Ready;
}

EquipmentResult Simulation::placeEquipment(const EquipmentPlan& plan, bool siteClear, BuildFunding funding)
{
    const auto status = checkEquipment(plan, siteClear, funding);
    if (status != EquipmentStatus::Ready) return {status};
    const Quantity cost = funding == BuildFunding::Debug ? 0 : equipmentSpec(plan.kind)->woodCost;
    auto next = state_.available;
    if (cost && !next.remove({Item::Wood,cost})) return {EquipmentStatus::MissingWood};
    const auto id = state_.lastEquipmentId+1;
    state_.equipment.emplace(id, Equipment{plan,cost});
    state_.lastEquipmentId = id;
    state_.available = next;
    return {EquipmentStatus::Placed,id};
}

EquipmentResult Simulation::moveEquipment(EquipmentId id, const EquipmentPlan& plan, bool siteClear)
{
    if (!id) return {EquipmentStatus::UnknownEquipment};
    const auto status = checkEquipment(plan, siteClear, BuildFunding::Materials, id);
    if (status != EquipmentStatus::Ready) return {status};
    state_.equipment.at(id).plan = plan;
    return {EquipmentStatus::Moved,id};
}

EquipmentResult Simulation::removeEquipment(EquipmentId id)
{
    const auto it = state_.equipment.find(id);
    if (it == state_.equipment.end()) return {EquipmentStatus::UnknownEquipment};
    const Quantity paid = it->second.woodUsed;
    auto next = state_.available;
    if (paid && (!next.add({Item::Wood,paid}) || (state_.craft && !next.canAdd(state_.craft->output))))
        return {EquipmentStatus::InventoryFull};
    state_.equipment.erase(it);
    state_.available = next;
    return {EquipmentStatus::Removed,id};
}

bool Simulation::validateEquipment(const State& state)
{
    std::map<BuildingId,std::vector<EquipmentPlan>> layouts;
    for (const auto& [id, unit] : state.equipment)
    {
        const auto* spec = equipmentSpec(unit.plan.kind);
        if (!id || id > state.lastEquipmentId || !spec || !state.shells.contains(unit.plan.building) ||
            (unit.woodUsed != 0 && unit.woodUsed != spec->woodCost)) return false;
        layouts[unit.plan.building].push_back(unit.plan);
    }
    for (const auto& [building, plans] : layouts)
    {
        if (checkLayout(state.shells.at(building).plan, plans) != EquipmentStatus::Ready) return false;
    }
    return true;
}
}
