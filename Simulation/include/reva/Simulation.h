#pragma once

#include "reva/Inventory.h"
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
    struct Source
    {
        Stack stack;
        bool requiresAxe;
        bool operator==(const Source&) const = default;
    };

public:
    // Only a running simulation can populate a snapshot. Restores copy all owned state.
    class Snapshot
    {
    public:
        bool operator==(const Snapshot&) const = default;

    private:
        friend class Simulation;
        SimulationClock clock;
        std::map<PickupId, Source> pickups;
        Inventory available;
        bool axeEquipped = false;
        std::optional<Craft> craft;
    };

    Simulation() = default;
    explicit Simulation(const Snapshot& snapshot) : state_(snapshot) {}
    [[nodiscard]] Snapshot snapshot() const { return state_; }

    [[nodiscard]] Duration elapsed() const noexcept { return state_.clock.elapsed(); }
    [[nodiscard]] const Inventory& inventory() const noexcept { return state_.available; }
    [[nodiscard]] const std::optional<Craft>& craft() const noexcept { return state_.craft; }
    [[nodiscard]] std::optional<Stack> pickup(PickupId id) const;
    [[nodiscard]] bool axeEquipped() const noexcept { return state_.axeEquipped; }

    [[nodiscard]] bool addPickup(PickupId id, Stack stack);
    [[nodiscard]] bool addTree(PickupId id, Quantity wood);
    [[nodiscard]] bool setAxeEquipped(bool equipped) noexcept;
    [[nodiscard]] GatherResult gather(PickupId id);
    [[nodiscard]] CraftResult startCraft(const Recipe& recipe);
    [[nodiscard]] bool setBlocked(bool blocked) noexcept;
    [[nodiscard]] bool advance(Duration delta) noexcept;

private:
    Snapshot state_;
};
}
