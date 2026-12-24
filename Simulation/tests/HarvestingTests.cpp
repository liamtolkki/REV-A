#include "Check.h"
#include "reva/Simulation.h"

#include <limits>

using namespace reva;
using namespace std::chrono_literals;

int main()
{
    Simulation world;
    CHECK(!world.addTree(40, 0));
    CHECK(!world.addTree(40, -1));
    CHECK(world.addTree(40, 3));
    CHECK(!world.addPickup(40, {Item::Wood, 3}));
    CHECK(!world.addTree(40, 5));
    const auto empty = world.snapshot();
    CHECK(!world.setAxeEquipped(true));
    CHECK(world.gather(40) == GatherResult::RequiresAxe);
    CHECK(world.snapshot() == empty);

    CHECK(world.addPickup(10, {Item::Stone, 1}));
    CHECK(world.addPickup(20, {Item::Stick, 2}));
    CHECK(world.addPickup(30, {Item::PlantFiber, 2}));
    for (PickupId id : {10, 20, 30})
    {
        CHECK(world.gather(id) == GatherResult::Gathered);
    }
    CHECK(world.startCraft(stoneAxeRecipe()).status == CraftStatus::Started);
    CHECK(world.advance(2s));
    const auto halfway = world.snapshot();
    CHECK(!world.setAxeEquipped(true));
    CHECK(world.gather(40) == GatherResult::RequiresAxe);
    CHECK(world.snapshot() == halfway);

    Simulation resumed(halfway);
    CHECK(resumed.advance(2s));
    CHECK(resumed.inventory().count(Item::Stick) == 1);
    CHECK(resumed.inventory().count(Item::StoneAxe) == 1);
    CHECK(resumed.gather(40) == GatherResult::RequiresAxe);
    CHECK(resumed.setAxeEquipped(true));
    CHECK(resumed.setAxeEquipped(false));
    CHECK(resumed.gather(40) == GatherResult::RequiresAxe);
    CHECK(resumed.setAxeEquipped(true));
    const auto standing = resumed.snapshot();
    const Recipe reuse{{{Item::StoneAxe, 1}}, {Item::Stick, 1}, 1s};
    CHECK(resumed.startCraft(reuse).status == CraftStatus::MissingIngredient);
    CHECK(resumed.snapshot() == standing);

    Simulation alternate(standing);
    for (auto* run : {&resumed, &alternate})
    {
        CHECK(run->axeEquipped());
        CHECK(run->gather(40) == GatherResult::Gathered);
        CHECK(run->pickup(40) == Stack{Item::Wood, 0});
        CHECK(run->inventory().count(Item::Wood) == 3);
        CHECK(run->inventory().count(Item::StoneAxe) == 1);
    }
    const auto felled = resumed.snapshot();
    CHECK(alternate.snapshot() == felled);
    Simulation restored(felled);
    CHECK(restored.gather(40) == GatherResult::Depleted);
    CHECK(restored.snapshot() == felled);

    Simulation full(standing);
    CHECK(full.addPickup(50, {Item::Wood, std::numeric_limits<Quantity>::max() - 3}));
    CHECK(full.gather(50) == GatherResult::Gathered);
    CHECK(full.startCraft({{{Item::Stick, 1}}, {Item::Wood, 1}, 1s}).status == CraftStatus::Started);
    CHECK(full.setBlocked(true));
    const auto stalled = full.snapshot();
    CHECK(full.gather(40) == GatherResult::InventoryFull);
    CHECK(full.snapshot() == stalled);
}
