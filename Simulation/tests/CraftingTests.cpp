#include "Check.h"
#include "reva/Simulation.h"

#include <limits>

using namespace reva;
using namespace std::chrono_literals;

int main()
{
    Simulation world;
    CHECK(!world.setBlocked(true));
    CHECK(world.addPickup(1, {Item::Stone, 3}));
    CHECK(world.gather(1) == GatherResult::Gathered);
    const auto before = world.snapshot();
    const Stack stone{Item::Stone, 1};
    const Stack axe{Item::StoneAxe, 1};
    constexpr auto limit = std::numeric_limits<Quantity>::max();

    for (const Recipe& invalid : std::vector<Recipe>{
        {{}, axe, 1s},
        {{stone}, axe, 0ms},
        {{stone}, axe, -1ms},
        {{stone}, {Item::StoneAxe, 0}, 1s},
        {{{Item::Count, 1}}, axe, 1s},
        {{{Item::Stone, -1}}, axe, 1s},
        {{stone, {Item::Stone, limit}}, axe, 1s}})
    {
        CHECK(world.startCraft(invalid).status == CraftStatus::InvalidRecipe);
        CHECK(world.snapshot() == before);
    }

    Recipe custom{{stone, {Item::Stone, 3}}, axe, 25ms};
    CHECK(world.startCraft(custom).missing == Item::Stone);
    CHECK(world.snapshot() == before);
    custom.inputs[1].quantity = 2;
    CHECK(world.startCraft(custom).status == CraftStatus::Started);
    custom.duration = 1ms;
    custom.output.quantity = 5;
    CHECK(world.craft());
    CHECK(world.craft()->reserved.count(Item::Stone) == 3);
    CHECK(world.inventory() == Inventory{});
    CHECK(world.advance(24ms));
    CHECK(world.craft());
    CHECK(world.craft()->progress == 24ms);
    const auto active = world.snapshot();
    CHECK(!world.advance(-1ms));
    CHECK(!world.advance(Duration::max()));
    CHECK(world.startCraft(custom).status == CraftStatus::Busy);
    CHECK(world.snapshot() == active);
    CHECK(world.advance(100ms));
    CHECK(world.elapsed() == 124ms);
    CHECK(!world.craft());
    CHECK(world.inventory().count(Item::StoneAxe) == 1);

    // A job needs room for its full output, and gathering must respect that reservation.
    CHECK(world.addPickup(2, stone));
    CHECK(world.gather(2) == GatherResult::Gathered);
    const auto ready = world.snapshot();
    Recipe bulk{{stone}, {Item::StoneAxe, limit}, 1ms};
    CHECK(world.startCraft(bulk).status == CraftStatus::InventoryFull);
    CHECK(world.snapshot() == ready);
    bulk.output.quantity = limit - 1;
    CHECK(world.startCraft(bulk).status == CraftStatus::Started);
    CHECK(world.setBlocked(true));
    CHECK(world.addPickup(3, axe));
    const auto blocked = world.snapshot();
    CHECK(world.gather(3) == GatherResult::InventoryFull);
    CHECK(world.snapshot() == blocked);
    CHECK(world.setBlocked(false));
    CHECK(world.advance(1ms));
    CHECK(world.inventory().count(Item::StoneAxe) == limit);
    CHECK(!world.craft());
}
