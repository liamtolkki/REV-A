#include "reva/Inventory.h"

#include <limits>

namespace reva
{
Quantity Inventory::count(Item item) const noexcept
{
    return item < Item::Count ? counts_[static_cast<std::size_t>(item)] : 0;
}

bool Inventory::canAdd(Stack stack) const noexcept
{
    return stack.valid() && stack.quantity <= std::numeric_limits<Quantity>::max() - count(stack.item);
}

bool Inventory::add(Stack stack) noexcept
{
    if (!canAdd(stack))
    {
        return false;
    }
    counts_[static_cast<std::size_t>(stack.item)] += stack.quantity;
    return true;
}

bool Inventory::remove(Stack stack) noexcept
{
    if (!stack.valid() || count(stack.item) < stack.quantity)
    {
        return false;
    }
    counts_[static_cast<std::size_t>(stack.item)] -= stack.quantity;
    return true;
}
}
