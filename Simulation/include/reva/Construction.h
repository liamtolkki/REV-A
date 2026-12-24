#pragma once

#include "reva/Inventory.h"
#include <array>

namespace reva
{
using BuildingId = std::uint64_t;
using EquipmentId = std::uint64_t;
enum class BuildFunding { Materials, Debug };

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

enum class EquipmentKind : std::uint8_t { Workbench, HandPress, StorageRack, Count };

struct Point2
{
    std::int64_t x = 0, y = 0;
    bool operator==(const Point2&) const = default;
};

struct Connection
{
    const char* name;
    Point2 position;
    std::int32_t z;
    std::uint8_t quarterTurns;
};

struct EquipmentSpec
{
    const char* name;
    std::int32_t width, depth, height, serviceDepth;
    Quantity woodCost;
    std::array<Connection, 2> connections;
};

// Coordinates are relative to the shell base, on a 25 cm grid. Local +X is the service face.
struct EquipmentPlan
{
    BuildingId building = 0;
    EquipmentKind kind = EquipmentKind::Workbench;
    std::int32_t x = 0, y = 0;
    std::uint8_t quarterTurns = 0;
    bool operator==(const EquipmentPlan&) const = default;
};

struct Equipment
{
    EquipmentPlan plan;
    Quantity woodUsed = 0;
    bool operator==(const Equipment&) const = default;
};

struct Rect
{
    std::int64_t minX, minY, maxX, maxY;
};

enum class EquipmentStatus { Ready, Placed, Moved, Removed, InvalidPlan, NeedsShell, Obstructed,
    AccessBlocked, MissingWood, UnknownEquipment, IdExhausted, InventoryFull };
struct EquipmentResult
{
    EquipmentStatus status;
    EquipmentId id = 0;
};

inline constexpr std::int32_t ShellSlabCm = 8;
inline constexpr std::int32_t ShellWallCm = 10;
inline constexpr std::int32_t ShellDoorCm = 120;
inline constexpr std::int32_t EquipmentGridCm = 25;

[[nodiscard]] const EquipmentSpec* equipmentSpec(EquipmentKind kind) noexcept;
[[nodiscard]] Point2 rotateQuarter(Point2 point, std::uint8_t turns) noexcept;
[[nodiscard]] Rect equipmentFootprint(const EquipmentPlan& plan) noexcept;
[[nodiscard]] Rect equipmentServiceArea(const EquipmentPlan& plan) noexcept;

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
