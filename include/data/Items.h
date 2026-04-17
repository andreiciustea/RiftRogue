#ifndef RIFTROGUE_ITEMS_H
#define RIFTROGUE_ITEMS_H

#include <functional>
#include <string>
#include <vector>

#include "entities/Champion.h"

// Small item catalog. Each item has a name, a gold cost, and a function
// that applies its effect to a Champion. Items are stackable; a new one
// is added by appending an entry in getShopItems().
struct Item
{
    std::string name;
    int cost;
    std::function<void(Champion&)> apply;
};

std::vector<Item> getShopItems();

#endif
