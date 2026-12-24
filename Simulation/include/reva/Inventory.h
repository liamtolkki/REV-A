#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace reva
{
enum class Item : std::uint8_t { Stone, Stick, PlantFiber, StoneAxe, Wood, Count };
using Quantity = std::int64_t;

struct Stack
{
    Item item = Item::Count;
    Quantity quantity = 0;

    [[nodiscard]] bool valid() const noexcept { return item < Item::Count && quantity > 0; }
    bool operator==(const Stack&) const = default;
};

class Inventory
{
public:
    [[nodiscard]] Quantity count(Item item) const noexcept;
    [[nodiscard]] bool canAdd(Stack stack) const noexcept;
    [[nodiscard]] bool add(Stack stack) noexcept;
    [[nodiscard]] bool remove(Stack stack) noexcept;
    bool operator==(const Inventory&) const = default;

private:
    std::array<Quantity, static_cast<std::size_t>(Item::Count)> counts_{};
};
}
