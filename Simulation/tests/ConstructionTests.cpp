#include "Check.h"
#include "reva/Simulation.h"

#include <limits>

using namespace reva;
using namespace std::chrono_literals;

int main()
{
    Simulation world;
    const ShellPlan plan{-600, 500, 200, 400, 300, 1};
    CHECK(validShellPlan(plan));
    CHECK(shellHalfX(plan) == 100 && shellHalfY(plan) == 200);
    CHECK(shellWoodCost(plan) == 3);
    CHECK(world.checkShell(plan, true) == PlacementStatus::MissingWood);
    CHECK(world.placeShell(plan, true).status == PlacementStatus::MissingWood);
    CHECK(world.inventory() == Inventory{} && world.shells().empty());

    CHECK(world.addPickup(10, {Item::Stone, 1}));
    CHECK(world.addPickup(20, {Item::Stick, 2}));
    CHECK(world.addPickup(30, {Item::PlantFiber, 2}));
    CHECK(world.addTree(40, 3));
    for (PickupId id : {10, 20, 30}) CHECK(world.gather(id) == GatherResult::Gathered);
    CHECK(world.startCraft(stoneAxeRecipe()).status == CraftStatus::Started);
    CHECK(world.advance(4s));
    CHECK(world.setAxeEquipped(true));
    CHECK(world.gather(40) == GatherResult::Gathered);
    const auto before = world.snapshot();
    CHECK(world.placeShell(plan, false).status == PlacementStatus::Obstructed);
    auto invalid = plan;
    invalid.x++;
    CHECK(world.placeShell(invalid, true).status == PlacementStatus::InvalidPlan);
    invalid = plan;
    invalid.quarterTurns = 4;
    CHECK(world.placeShell(invalid, true).status == PlacementStatus::InvalidPlan);
    invalid = plan;
    invalid.height = std::numeric_limits<std::int32_t>::max();
    CHECK(world.placeShell(invalid, true).status == PlacementStatus::InvalidPlan);
    CHECK(world.snapshot() == before);

    const auto result = world.placeShell(plan, true);
    CHECK(result.status == PlacementStatus::Placed && result.id == 1);
    CHECK(world.shells().at(1) == Shell{plan, 3});
    CHECK(world.inventory().count(Item::Wood) == 0);
    CHECK(world.inventory().count(Item::StoneAxe) == 1);
    CHECK(world.axeEquipped());
    const auto placed = world.snapshot();
    CHECK(world.placeShell(plan, true).status == PlacementStatus::Obstructed);
    CHECK(world.snapshot() == placed);
    const auto validated = Simulation::validateSnapshot(placed.data());
    CHECK(validated && *validated == placed);
    Simulation restored(*validated);
    CHECK(restored.gather(40) == GatherResult::Depleted);
    CHECK(restored.placeShell(plan, true).status == PlacementStatus::Obstructed);
    CHECK(restored.snapshot() == placed);

    auto adjacent = plan;
    adjacent.x += 200;
    CHECK(!shellsOverlap(plan, adjacent));
    adjacent.quarterTurns = 0;
    CHECK(shellsOverlap(plan, adjacent));
    adjacent.x += 100;
    CHECK(!shellsOverlap(plan, adjacent));
    CHECK(restored.addPickup(50, {Item::Wood, 3}));
    CHECK(restored.gather(50) == GatherResult::Gathered);
    CHECK(restored.startCraft({{{Item::Wood, 1}}, {Item::Stick, 1}, 1s}).status == CraftStatus::Started);
    CHECK(restored.setBlocked(true));
    const auto stalled = restored.snapshot();
    CHECK(restored.placeShell(adjacent, true).status == PlacementStatus::MissingWood);
    CHECK(restored.snapshot() == stalled);
    CHECK(restored.addPickup(60, {Item::Wood, 1}));
    CHECK(restored.gather(60) == GatherResult::Gathered);
    CHECK(restored.placeShell(adjacent, true).id == 2);
    CHECK(restored.craft() && restored.craft()->blocked && restored.craft()->reserved.count(Item::Wood) == 1);
    const auto both = restored.snapshot();
    auto corrupt = both.data();
    corrupt.shells.at(2).plan = plan;
    CHECK(!Simulation::validateSnapshot(corrupt));
    corrupt = both.data();
    corrupt.shells.at(1).woodUsed = 2;
    CHECK(!Simulation::validateSnapshot(corrupt));
    corrupt = both.data();
    corrupt.shells.erase(1);
    CHECK(!Simulation::validateSnapshot(corrupt));
    CHECK(Simulation::validateSnapshot(both.data()) == both);
    CHECK(restored.inventory().count(Item::Wood) == 0);
    Simulation resumed(*Simulation::validateSnapshot(both.data()));
    CHECK(resumed.advance(1s) && resumed.craft() == restored.craft());
    CHECK(resumed.setBlocked(false) && resumed.advance(1s));
    CHECK(!resumed.craft() && resumed.inventory().count(Item::Stick) == 2 && resumed.shells() == restored.shells());
}
