#pragma once

#include "reva/Inventory.h"

namespace reva
{
using BuildingId = std::uint64_t;

// Base centre on the flat ground plane, in centimetres. Local +X is the entrance.
struct ShellPlan
{
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t width = 300;  // Local Y
    std::int32_t depth = 200;  // Local X
    std::int32_t height = 200;
    std::uint8_t quarterTurns = 0;
    bool operator==(const ShellPlan&) const = default;
};

struct Shell
{
    ShellPlan plan;
    Quantity woodUsed = 0;
    bool operator==(const Shell&) const = default;
};

enum class PlacementStatus { Ready, Placed, InvalidPlan, Obstructed, MissingWood, IdExhausted };
struct PlacementResult
{
    PlacementStatus status;
    BuildingId id = 0;
};

[[nodiscard]] bool validShellPlan(const ShellPlan& plan) noexcept;
[[nodiscard]] Quantity shellWoodCost(const ShellPlan& plan) noexcept;
[[nodiscard]] std::int32_t shellHalfX(const ShellPlan& plan) noexcept;
[[nodiscard]] std::int32_t shellHalfY(const ShellPlan& plan) noexcept;
[[nodiscard]] bool shellsOverlap(const ShellPlan& a, const ShellPlan& b) noexcept;
}
