#ifndef RIFTROGUE_SHOP_H
#define RIFTROGUE_SHOP_H

#include <SDL.h>
#include <vector>

#include "data/Items.h"

class Champion;

// Simple item shop. Toggled with B; while open, keys 1-4 purchase the
// item in that slot. Gold and stats live on the Champion this class
// just wires input to Item::apply and keeps a per-slot purchase count
// for display.
//
// The shop does not pause the game; leaving it open in lane is a
// deliberate risk.
class Shop
{
public:
    Shop();

    void toggle();
    bool isOpen() const;
    bool tryBuyItem(Champion& player, int slotIndex);

    void render(SDL_Renderer* renderer,
                const Champion& player,
                int windowWidth,
                int windowHeight) const;

    const std::vector<int>& getPurchaseCounts() const;
    const std::vector<Item>& getItems() const;

    void reset();

private:
    bool m_isOpen;
    std::vector<Item> m_items;
    std::vector<int>  m_purchaseCounts;
};

#endif
