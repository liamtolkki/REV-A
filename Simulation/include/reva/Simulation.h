#pragma once

#include "reva/Inventory.h"
#include "reva/Construction.h"
#include "reva/SimulationClock.h"

#include <map>
#include <optional>
#include <vector>

namespace reva
{
using PickupId = std::uint64_t;
using Duration = SimulationClock::Duration;

struct Recipe
{
    std::vector<Stack> inputs;
    Stack output;
    Duration duration{};
};

// Experimental starting recipe. Hosts can edit the returned value before starting work.
[[nodiscard]] Recipe stoneAxeRecipe();

struct Craft
{
    Inventory reserved;
    Stack output;
    Duration duration{};
    Duration progress{};
    bool blocked = false;
    bool operator==(const Craft&) const = default;
};

enum class GatherResult { Gathered, UnknownPickup, Depleted, RequiresAxe, InventoryFull };
enum class CraftStatus { Started, Busy, InvalidRecipe, MissingIngredient, InventoryFull };

struct CraftResult
{
    CraftStatus status;
    std::optional<Item> missing{};
};

class Simulation
{
public:
    struct Source
    {
        Stack stack;
        Quantity initialQuantity;
        bool requiresAxe;
        bool operator==(const Source&) const = default;
    };

    // Untrusted persistence records must pass validation before becoming a snapshot.
    struct State
    {
        SimulationClock clock;
        std::map<PickupId, Source> pickups;
        Inventory available;
        bool axeEquipped = false;
        std::optional<Craft> craft;
        std::map<BuildingId, Shell> shells;
        std::map<EquipmentId, Equipment> equipment;
        EquipmentId lastEquipmentId = 0;
        bool operator==(const State&) const = default;
    };

    class Snapshot
    {
    public:
        Snapshot() = default;
        [[nodiscard]] const State& data() const & noexcept { return data_; }
        const State& data() const && = delete;
        bool operator==(const Snapshot&) const = default;

    private:
        friend class Simulation;
        explicit Snapshot(const State& data) : data_(data) {}
        State data_;
    };

    Simulation() = default;
    explicit Simulation(const Snapshot& snapshot) : state_(snapshot.data_) {}
    [[nodiscard]] Snapshot snapshot() const { return Snapshot(state_); }
    [[nodiscard]] static std::optional<Snapshot> validateSnapshot(const State& data);
    [[nodiscard]] bool matchesSources(const Snapshot& snapshot) const noexcept;

    [[nodiscard]] Duration elapsed() const noexcept { return state_.clock.elapsed(); }
    [[nodiscard]] const Inventory& inventory() const noexcept { return state_.available; }
    [[nodiscard]] const std::optional<Craft>& craft() const noexcept { return state_.craft; }
    [[nodiscard]] std::optional<Stack> pickup(PickupId id) const;
    [[nodiscard]] bool axeEquipped() const noexcept { return state_.axeEquipped; }
    [[nodiscard]] const std::map<BuildingId, Shell>& shells() const noexcept { return state_.shells; }
    [[nodiscard]] const std::map<EquipmentId, Equipment>& equipment() const noexcept { return state_.equipment; }

    [[nodiscard]] bool addPickup(PickupId id, Stack stack);
    [[nodiscard]] bool addTree(PickupId id, Quantity wood);
    [[nodiscard]] bool setAxeEquipped(bool equipped) noexcept;
    [[nodiscard]] GatherResult gather(PickupId id);
    [[nodiscard]] CraftResult startCraft(const Recipe& recipe);
    [[nodiscard]] bool setBlocked(bool blocked) noexcept;
    [[nodiscard]] bool advance(Duration delta) noexcept;
    // The host supplies the static terrain and obstruction check at command time.
    [[nodiscard]] PlacementStatus checkShell(const ShellPlan& plan, bool siteClear, BuildFunding funding = BuildFunding::Materials) const noexcept;
    [[nodiscard]] PlacementResult placeShell(const ShellPlan& plan, bool siteClear, BuildFunding funding = BuildFunding::Materials);
    [[nodiscard]] EquipmentStatus checkEquipment(const EquipmentPlan& plan, bool siteClear,
        BuildFunding funding = BuildFunding::Materials, EquipmentId moving = 0) const;
    [[nodiscard]] EquipmentResult placeEquipment(const EquipmentPlan& plan, bool siteClear, BuildFunding funding = BuildFunding::Materials);
    [[nodiscard]] EquipmentResult moveEquipment(EquipmentId id, const EquipmentPlan& plan, bool siteClear);
    [[nodiscard]] EquipmentResult removeEquipment(EquipmentId id);

private:
    [[nodiscard]] static bool validateEquipment(const State& state);
    State state_;
};
}
