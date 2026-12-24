#include "Check.h"
#include "reva/Simulation.h"

#include <limits>

using namespace reva;
using namespace std::chrono_literals;

int main()
{
    Simulation world;
    CHECK(world.addPickup(10, {Item::Stone, 1}));
    CHECK(world.addPickup(20, {Item::Stick, 2}));
    CHECK(world.addPickup(30, {Item::PlantFiber, 2}));
    CHECK(world.addTree(40, 3));
    const auto initial = world.snapshot();
    for (PickupId id : {10, 20, 30}) CHECK(world.gather(id) == GatherResult::Gathered);
    CHECK(world.startCraft(stoneAxeRecipe()).status == CraftStatus::Started);
    CHECK(world.advance(2s));
    CHECK(world.setBlocked(true));
    const auto halfway = world.snapshot();
    const auto restored = Simulation::validateSnapshot(halfway.data());
    CHECK(restored && *restored == halfway);
    CHECK(Simulation(initial).matchesSources(*restored));

    auto invalid = halfway.data();
    invalid.pickups.at(20).stack.quantity = 1;
    CHECK(!Simulation::validateSnapshot(invalid));
    invalid = halfway.data();
    invalid.pickups.at(40).stack.item = Item::Stone;
    CHECK(!Simulation::validateSnapshot(invalid));
    invalid = halfway.data();
    invalid.axeEquipped = true;
    CHECK(!Simulation::validateSnapshot(invalid));
    invalid = halfway.data();
    invalid.craft->progress = invalid.craft->duration;
    CHECK(!Simulation::validateSnapshot(invalid));
    invalid = halfway.data();
    invalid.craft->progress = -1ms;
    CHECK(!Simulation::validateSnapshot(invalid));
    invalid = halfway.data();
    invalid.craft->reserved = {};
    CHECK(!Simulation::validateSnapshot(invalid));
    invalid = halfway.data();
    CHECK(invalid.available.add({Item::StoneAxe, std::numeric_limits<Quantity>::max()}));
    CHECK(!Simulation::validateSnapshot(invalid));

    auto changed = halfway.data();
    changed.pickups.erase(10);
    CHECK(!world.matchesSources(*Simulation::validateSnapshot(changed)));
    changed = halfway.data();
    changed.pickups.at(10).initialQuantity = 2;
    CHECK(!world.matchesSources(*Simulation::validateSnapshot(changed)));

    Simulation resumed(*restored);
    CHECK(resumed.advance(1s));
    CHECK(resumed.craft() == world.craft());
    CHECK(resumed.setBlocked(false));
    CHECK(resumed.advance(2s));
    CHECK(resumed.setAxeEquipped(true));
    CHECK(resumed.gather(40) == GatherResult::Gathered);
    const auto finished = resumed.snapshot();
    Simulation loaded(*Simulation::validateSnapshot(finished.data()));
    CHECK(loaded.gather(40) == GatherResult::Depleted);
    CHECK(loaded.snapshot() == finished);
    CHECK(loaded.inventory().count(Item::StoneAxe) == 1);
    CHECK(loaded.inventory().count(Item::Stick) == 1);
    CHECK(loaded.inventory().count(Item::Wood) == 3);
}
