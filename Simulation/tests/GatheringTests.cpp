#include "Check.h"
#include "reva/Simulation.h"

#include <limits>

using namespace reva;

int main()
{
    Simulation world;
    CHECK(world.inventory() == Inventory{});
    CHECK(!world.craft());
    CHECK(!world.addPickup(42, {Item::Stone, 0}));
    CHECK(!world.addPickup(42, {Item::Count, 1}));
    CHECK(!world.pickup(42));
    CHECK(world.addPickup(42, {Item::Stone, 1}));
    CHECK(!world.addPickup(42, {Item::Stick, 2}));
    const auto untouched = world.snapshot();
    CHECK(world.gather(42) == GatherResult::Gathered);
    CHECK(world.pickup(42) == Stack{Item::Stone, 0});
    CHECK(world.inventory().count(Item::Stone) == 1);
    CHECK(Simulation(untouched).pickup(42) == Stack{Item::Stone, 1});

    const auto collected = world.snapshot();
    Simulation restored(collected);
    for (auto* instance : {&world, &restored})
    {
        CHECK(!instance->addPickup(42, {Item::Stone, 1}));
        CHECK(instance->gather(42) == GatherResult::Depleted);
        CHECK(instance->gather(99) == GatherResult::UnknownPickup);
        CHECK(instance->snapshot() == collected);
    }

    CHECK(restored.addPickup(99, {Item::Stone, std::numeric_limits<Quantity>::max()}));
    const auto full = restored.snapshot();
    CHECK(restored.gather(99) == GatherResult::InventoryFull);
    CHECK(restored.snapshot() == full);
    CHECK(world.snapshot() == collected);
}
