#include "Check.h"
#include "reva/Simulation.h"

#include <algorithm>
#include <vector>

using namespace reva;
using namespace std::chrono_literals;

// Stop at command boundaries, even if an update would otherwise step past one.
static void advanceTo(Simulation& world, Duration target, Duration step)
{
    CHECK(world.elapsed() <= target);
    while (world.elapsed() < target)
    {
        CHECK(world.advance(std::min(step, target - world.elapsed())));
    }
    CHECK(world.elapsed() == target);
}

static std::vector<Simulation::Snapshot> replay(Duration step, bool reload)
{
    Simulation world;
    std::vector<Simulation::Snapshot> checkpoints;
    CHECK(world.inventory() == Inventory{});
    CHECK(world.addPickup(10, {Item::Stone, 1}));
    CHECK(world.addPickup(20, {Item::Stick, 2}));
    CHECK(world.addPickup(30, {Item::PlantFiber, 2}));
    CHECK(world.gather(10) == GatherResult::Gathered);
    CHECK(world.gather(10) == GatherResult::Depleted);
    advanceTo(world, 100ms, step);
    CHECK(world.gather(20) == GatherResult::Gathered);

    const auto recipe = stoneAxeRecipe();
    const auto before = world.snapshot();
    const auto result = world.startCraft(recipe);
    CHECK(result.status == CraftStatus::MissingIngredient);
    CHECK(result.missing == Item::PlantFiber);
    CHECK(world.snapshot() == before);
    advanceTo(world, 300ms, step);
    CHECK(!world.craft());
    CHECK(world.gather(30) == GatherResult::Gathered);
    const auto gathered = world.inventory();
    CHECK(world.startCraft(recipe).status == CraftStatus::Started);
    CHECK(world.craft());
    CHECK(world.craft()->progress == 0ms);
    CHECK(world.advance(0ms));
    checkpoints.push_back(world.snapshot());

    advanceTo(world, 2300ms, step);
    CHECK(world.craft());
    CHECK(world.craft()->progress == 2s);
    CHECK(world.craft()->duration == 4s);
    checkpoints.push_back(world.snapshot());
    if (reload)
    {
        world = Simulation(checkpoints.back());
    }
    CHECK(world.setBlocked(true));
    advanceTo(world, 2800ms, step);
    checkpoints.push_back(world.snapshot());
    if (reload)
    {
        world = Simulation(checkpoints.back());
    }
    advanceTo(world, 3300ms, step);
    CHECK(world.craft());
    CHECK(world.craft()->blocked);
    CHECK(world.craft()->progress == 2s);
    CHECK(world.gather(10) == GatherResult::Depleted);
    CHECK(world.startCraft(recipe).status == CraftStatus::Busy);
    for (const auto input : recipe.inputs)
    {
        const auto reserved = world.craft()->reserved.count(input.item);
        CHECK(reserved == input.quantity);
        CHECK(world.inventory().count(input.item) + reserved == gathered.count(input.item));
    }
    CHECK(world.setBlocked(false));
    advanceTo(world, 5299ms, step);
    CHECK(world.craft());
    CHECK(world.craft()->progress == 3999ms);
    CHECK(world.inventory().count(Item::StoneAxe) == 0);
    checkpoints.push_back(world.snapshot());

    advanceTo(world, 5300ms, step);
    CHECK(!world.craft());
    CHECK(world.pickup(10) == Stack{Item::Stone, 0});
    CHECK(world.pickup(20) == Stack{Item::Stick, 0});
    CHECK(world.pickup(30) == Stack{Item::PlantFiber, 0});
    Inventory expected;
    CHECK(expected.add({Item::Stick, 1}));
    CHECK(expected.add({Item::StoneAxe, 1}));
    CHECK(world.inventory() == expected);
    checkpoints.push_back(world.snapshot());
    if (reload)
    {
        world = Simulation(checkpoints.back());
    }
    advanceTo(world, 10s, step);
    CHECK(world.inventory() == expected);
    CHECK(!world.craft());
    checkpoints.push_back(world.snapshot());
    return checkpoints;
}

int main()
{
    const auto baseline = replay(10000ms, false);
    CHECK(replay(10000ms, true) == baseline);
    CHECK(replay(1ms, false) == baseline);
    CHECK(replay(17ms, true) == baseline);
    CHECK(replay(333ms, true) == baseline);
}
