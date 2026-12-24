#include "Check.h"
#include "reva/Simulation.h"

#include <limits>

using namespace reva;
using namespace std::chrono_literals;

int main()
{
    Simulation world;
    const ShellPlan shell{0,0,400,400,300,0};
    CHECK(world.placeShell(shell,true).status == PlacementStatus::MissingWood);
    CHECK(world.placeShell(shell,false,BuildFunding::Debug).status == PlacementStatus::Obstructed);
    CHECK(world.addPickup(1,{Item::Wood,6}) && world.gather(1) == GatherResult::Gathered);
    CHECK(world.placeShell(shell,true).id == 1);
    CHECK(world.inventory().count(Item::Wood) == 2);

    EquipmentPlan bench{1,EquipmentKind::Workbench,-100,-100,0};
    EquipmentPlan press{1,EquipmentKind::HandPress,-25,-100,0};
    CHECK(world.placeEquipment({0,EquipmentKind::Workbench,0,0,0},true).status == EquipmentStatus::NeedsShell);
    CHECK(world.placeEquipment(bench,false).status == EquipmentStatus::Obstructed);
    CHECK(world.placeEquipment(bench,true).id == 1);
    CHECK(world.inventory().count(Item::Wood) == 1);
    const auto installed = world.snapshot();
    CHECK(world.placeEquipment(press,true).status == EquipmentStatus::AccessBlocked);
    CHECK(world.placeEquipment(bench,true).status == EquipmentStatus::Obstructed);
    CHECK(world.snapshot() == installed);
    auto invalid = bench;
    invalid.kind = EquipmentKind::StorageRack;
    CHECK(world.moveEquipment(1,invalid,true).status == EquipmentStatus::InvalidPlan);
    invalid = bench;
    invalid.x = 175;
    CHECK(world.moveEquipment(1,invalid,true).status != EquipmentStatus::Moved);
    CHECK(world.snapshot() == installed);

    bench.y = 100;
    bench.quarterTurns = 3;
    CHECK(world.moveEquipment(1,bench,true).status == EquipmentStatus::Moved);
    CHECK(world.equipment().at(1) == Equipment{bench,1});
    CHECK(world.inventory().count(Item::Wood) == 1);
    CHECK(world.placeEquipment(press,true).id == 2);
    CHECK(world.inventory().count(Item::Wood) == 0);
    const auto workshop = world.snapshot();
    CHECK(Simulation::validateSnapshot(workshop.data()) == workshop);
    Simulation restored(*Simulation::validateSnapshot(workshop.data()));
    CHECK(restored.removeEquipment(1).status == EquipmentStatus::Removed);
    CHECK(restored.removeEquipment(2).status == EquipmentStatus::Removed);
    CHECK(restored.removeEquipment(2).status == EquipmentStatus::UnknownEquipment);
    CHECK(restored.inventory().count(Item::Wood) == 2);
    CHECK(restored.shells().at(1) == Shell{shell,4});
    const auto emptyInterior = restored.snapshot();
    CHECK(Simulation::validateSnapshot(emptyInterior.data()) == emptyInterior);
    Simulation storage(emptyInterior);
    const EquipmentPlan rack{1,EquipmentKind::StorageRack,-100,0,0};
    CHECK(storage.placeEquipment(rack,true).id == 3);
    CHECK(storage.inventory().count(Item::Wood) == 1);
    CHECK(storage.equipment().at(3) == Equipment{rack,1});

    auto bad = workshop.data();
    bad.equipment.at(2).plan = press;
    bad.equipment.at(1).plan.y = -100;
    CHECK(!Simulation::validateSnapshot(bad));
    bad = workshop.data();
    bad.lastEquipmentId = 1;
    CHECK(!Simulation::validateSnapshot(bad));
    bad = workshop.data();
    bad.equipment.at(2).woodUsed = 2;
    CHECK(!Simulation::validateSnapshot(bad));

    Simulation debug;
    CHECK(debug.placeShell(shell,true,BuildFunding::Debug).id == 1);
    CHECK(debug.shells().at(1).woodUsed == 0 && debug.inventory() == Inventory{});
    CHECK(debug.placeEquipment(rack,false,BuildFunding::Debug).status == EquipmentStatus::Obstructed);
    CHECK(debug.placeEquipment(rack,true,BuildFunding::Debug).id == 1);
    CHECK(debug.equipment().at(1).woodUsed == 0 && debug.inventory() == Inventory{});
    const auto debugSave = debug.snapshot();
    Simulation debugReload(*Simulation::validateSnapshot(debugSave.data()));
    CHECK(debugReload.removeEquipment(1).status == EquipmentStatus::Removed);
    CHECK(debugReload.inventory() == Inventory{});
    CHECK(debugReload.placeEquipment(rack,true).status == EquipmentStatus::MissingWood);
    CHECK(debugReload.placeEquipment(rack,true,BuildFunding::Debug).id == 2);

    Simulation capacity;
    CHECK(capacity.placeShell(shell,true,BuildFunding::Debug).id == 1);
    CHECK(capacity.addPickup(1,{Item::Wood,1}) && capacity.gather(1) == GatherResult::Gathered);
    CHECK(capacity.placeEquipment(rack,true).id == 1);
    CHECK(capacity.addPickup(2,{Item::Wood,std::numeric_limits<Quantity>::max()-1}) && capacity.gather(2) == GatherResult::Gathered);
    CHECK(capacity.addPickup(3,{Item::Stick,1}) && capacity.gather(3) == GatherResult::Gathered);
    CHECK(capacity.startCraft({{{Item::Stick,1}},{Item::Wood,1},1s}).status == CraftStatus::Started);
    CHECK(capacity.setBlocked(true));
    const auto blocked = capacity.snapshot();
    CHECK(capacity.removeEquipment(1).status == EquipmentStatus::InventoryFull);
    CHECK(capacity.snapshot() == blocked);
}
