#include "reva/Simulation.h"

namespace reva
{
Recipe stoneAxeRecipe()
{
    return {{{Item::Stone, 1}, {Item::Stick, 1}, {Item::PlantFiber, 2}},
            {Item::StoneAxe, 1}, std::chrono::seconds{4}};
}

std::optional<Simulation::Snapshot> Simulation::validateSnapshot(const State& data)
{
    for (const auto& [id, source] : data.pickups)
    {
        if (source.stack.item >= Item::Count || source.initialQuantity <= 0 ||
            (source.stack.quantity != 0 && source.stack.quantity != source.initialQuantity) ||
            (source.requiresAxe && source.stack.item != Item::Wood))
        {
            return std::nullopt;
        }
    }
    if (data.axeEquipped && data.available.count(Item::StoneAxe) == 0)
    {
        return std::nullopt;
    }
    if (data.craft)
    {
        const auto& job = *data.craft;
        if (job.reserved == Inventory{} || !data.available.canAdd(job.output) ||
            job.duration <= Duration::zero() || job.progress < Duration::zero() ||
            job.progress >= job.duration || job.progress > data.clock.elapsed())
        {
            return std::nullopt;
        }
    }
    BuildingId previous = 0;
    for (auto it = data.shells.begin(); it != data.shells.end(); ++it)
    {
        const auto& [id, shell] = *it;
        if (id != previous + 1 || !validShellPlan(shell.plan) ||
            (shell.woodUsed != 0 && shell.woodUsed != shellWoodCost(shell.plan)))
            return std::nullopt;
        for (auto other = data.shells.begin(); other != it; ++other)
        {
            if (shellsOverlap(shell.plan, other->second.plan)) return std::nullopt;
        }
        previous = id;
    }
    if (!validateEquipment(data)) return std::nullopt;
    return Snapshot(data);
}

bool Simulation::matchesSources(const Snapshot& snapshot) const noexcept
{
    const auto& sources = snapshot.data_.pickups;
    if (sources.size() != state_.pickups.size()) return false;
    for (const auto& [id, placed] : state_.pickups)
    {
        const auto it = sources.find(id);
        if (it == sources.end() || it->second.stack.item != placed.stack.item ||
            it->second.initialQuantity != placed.initialQuantity || it->second.requiresAxe != placed.requiresAxe)
        {
            return false;
        }
    }
    return true;
}

std::optional<Stack> Simulation::pickup(PickupId id) const
{
    const auto it = state_.pickups.find(id);
    if (it == state_.pickups.end())
    {
        return std::nullopt;
    }
    return it->second.stack;
}

bool Simulation::addPickup(PickupId id, Stack stack)
{
    return stack.valid() && state_.pickups.emplace(id, Source{stack, stack.quantity, false}).second;
}

bool Simulation::addTree(PickupId id, Quantity wood)
{
    return wood > 0 && state_.pickups.emplace(id, Source{{Item::Wood, wood}, wood, true}).second;
}

bool Simulation::setAxeEquipped(bool equipped) noexcept
{
    if (equipped && state_.available.count(Item::StoneAxe) == 0)
    {
        return false;
    }
    state_.axeEquipped = equipped;
    return true;
}

GatherResult Simulation::gather(PickupId id)
{
    const auto it = state_.pickups.find(id);
    if (it == state_.pickups.end())
    {
        return GatherResult::UnknownPickup;
    }
    auto& source = it->second.stack;
    if (source.quantity == 0)
    {
        return GatherResult::Depleted;
    }
    if (it->second.requiresAxe && !state_.axeEquipped)
    {
        return GatherResult::RequiresAxe;
    }

    // Keep room for the active job's output even if gathering continues during a stall.
    auto next = state_.available;
    if (!next.add(source) || (state_.craft && !next.canAdd(state_.craft->output)))
    {
        return GatherResult::InventoryFull;
    }
    state_.available = next;
    source.quantity = 0;
    return GatherResult::Gathered;
}

CraftResult Simulation::startCraft(const Recipe& recipe)
{
    if (state_.craft)
    {
        return {CraftStatus::Busy};
    }
    if (recipe.inputs.empty() || !recipe.output.valid() || recipe.duration <= Duration::zero())
    {
        return {CraftStatus::InvalidRecipe};
    }

    Inventory reserved;
    for (const Stack input : recipe.inputs)
    {
        if (!reserved.add(input))
        {
            return {CraftStatus::InvalidRecipe};
        }
    }

    // Stage all withdrawals together. A missing ingredient leaves the original stock intact.
    auto next = state_.available;
    for (const Stack input : recipe.inputs)
    {
        // The equipped axe is counted in inventory but cannot also be reserved.
        if (!next.remove(input) || (state_.axeEquipped && next.count(Item::StoneAxe) == 0))
        {
            return {CraftStatus::MissingIngredient, input.item};
        }
    }
    if (!next.canAdd(recipe.output))
    {
        return {CraftStatus::InventoryFull};
    }
    state_.available = next;
    state_.craft = Craft{reserved, recipe.output, recipe.duration};
    return {CraftStatus::Started};
}

bool Simulation::setBlocked(bool blocked) noexcept
{
    if (!state_.craft)
    {
        return false;
    }
    state_.craft->blocked = blocked;
    return true;
}

bool Simulation::advance(Duration delta) noexcept
{
    auto nextClock = state_.clock;
    if (!nextClock.advance(delta))
    {
        return false;
    }
    auto& job = state_.craft;
    if (job && !job->blocked)
    {
        if (delta < job->duration - job->progress)
        {
            job->progress += delta;
        }
        else
        {
            // Consume the reservation only when the output has been deposited.
            if (!state_.available.add(job->output))
            {
                return false;
            }
            job.reset();
        }
    }
    state_.clock = nextClock;
    return true;
}
}
