#include "Check.h"
#include "reva/Inventory.h"

#include <limits>

using namespace reva;

int main()
{
    Inventory stock;
    CHECK(stock.count(Item::Stone) == 0);
    CHECK(stock.add({Item::Stone, 3}));
    CHECK(stock.add({Item::Stone, 1}));
    CHECK(stock.add({Item::Stick, 1}));
    CHECK(stock.remove({Item::Stone, 3}));
    CHECK(stock.count(Item::Stone) == 1);
    CHECK(stock.count(Item::Stick) == 1);

    const auto before = stock;
    CHECK(!stock.remove({Item::Stone, 2}));
    CHECK(!stock.remove({Item::PlantFiber, 1}));
    CHECK(!stock.add({Item::Stone, 0}));
    CHECK(!stock.remove({Item::Stone, 0}));
    CHECK(!stock.add({Item::Stone, -1}));
    CHECK(!stock.remove({Item::Stone, std::numeric_limits<Quantity>::min()}));
    CHECK(!stock.add({static_cast<Item>(255), 1}));
    CHECK(!stock.remove({Item::Count, 1}));
    CHECK(stock == before);

    constexpr auto limit = std::numeric_limits<Quantity>::max();
    CHECK(stock.add({Item::Stone, limit - 1}));
    CHECK(!stock.add({Item::Stone, 1}));
    CHECK(stock.count(Item::Stone) == limit);
    CHECK(stock.remove({Item::Stone, limit}));
    CHECK(stock.count(Item::Stone) == 0);
}
