#include "systems/Shop.h"

#include <algorithm>
#include <string>

#include "entities/Champion.h"
#include "systems/BitmapFont.h"

Shop::Shop()
    : m_isOpen(false),
      m_items(getShopItems()),
      m_purchaseCounts(m_items.size(), 0)
{
}

void Shop::toggle()
{
    m_isOpen = !m_isOpen;
}

bool Shop::isOpen() const
{
    return m_isOpen;
}

bool Shop::tryBuyItem(Champion& player, int slotIndex)
{
    // Digit presses outside an open shop are a no-op.
    if (!m_isOpen) return false;

    if (slotIndex < 0 || slotIndex >= static_cast<int>(m_items.size()))
    {
        return false;
    }

    // Can't shop while dead.
    if (!player.isAlive()) return false;

    const Item& item = m_items[slotIndex];
    if (!player.spendGold(item.cost))
    {
        // Unaffordable: UI already shows the cost in red.
        return false;
    }

    item.apply(player);
    m_purchaseCounts[slotIndex] += 1;
    return true;
}

const std::vector<int>& Shop::getPurchaseCounts() const
{
    return m_purchaseCounts;
}

const std::vector<Item>& Shop::getItems() const
{
    return m_items;
}

void Shop::reset()
{
    m_isOpen = false;
    std::fill(m_purchaseCounts.begin(), m_purchaseCounts.end(), 0);
}

void Shop::render(SDL_Renderer* renderer,
                  const Champion& player,
                  int windowWidth,
                  int windowHeight) const
{
    if (!m_isOpen || renderer == nullptr) return;

    // Panel occupies the right side of the screen, from near-top to
    // near-bottom. Items listed top-down.
    const float panelW = 360.0f;
    const float panelH = 440.0f;
    const float panelX = windowWidth - panelW - 20.0f;
    const float panelY = (windowHeight - panelH) * 0.5f;

    // Panel background.
    SDL_FRect panel{ panelX, panelY, panelW, panelH };
    SDL_SetRenderDrawColor(renderer, 20, 20, 30, 235);
    SDL_RenderFillRectF(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, 180, 180, 200, 255);
    SDL_RenderDrawRectF(renderer, &panel);

    // Title.
    BitmapFont::drawText(renderer, "SHOP",
                         panelX + 20.0f, panelY + 16.0f, 3,
                         255, 230, 120);

    // Gold readout, duplicated in the shop panel so the player doesn't
    // have to look across the screen to check balance mid-purchase.
    const std::string goldStr = "GOLD: " + std::to_string(player.getGold());
    BitmapFont::drawText(renderer, goldStr,
                         panelX + 20.0f, panelY + 58.0f, 2,
                         255, 215, 90);

    BitmapFont::drawText(renderer, "PRESS 1-4 TO BUY",
                         panelX + 20.0f, panelY + 86.0f, 1,
                         180, 180, 180);
    BitmapFont::drawText(renderer, "PRESS B TO CLOSE",
                         panelX + 20.0f, panelY + 100.0f, 1,
                         180, 180, 180);

    // Item rows.
    float rowY = panelY + 128.0f;
    const float rowHeight = 70.0f;

    for (std::size_t i = 0; i < m_items.size(); ++i)
    {
        const Item& item = m_items[i];
        const bool canAfford = (player.getGold() >= item.cost);

        // Row backdrop.
        SDL_FRect row{ panelX + 12.0f, rowY, panelW - 24.0f, rowHeight - 8.0f };
        SDL_SetRenderDrawColor(renderer, 35, 35, 50, 255);
        SDL_RenderFillRectF(renderer, &row);
        SDL_SetRenderDrawColor(renderer, canAfford ? 120 : 80,
                                         canAfford ? 140 : 80,
                                         canAfford ? 160 : 80, 255);
        SDL_RenderDrawRectF(renderer, &row);

        // Slot number ("1.")
        const std::string slotStr = std::to_string(i + 1) + ".";
        BitmapFont::drawText(renderer, slotStr,
                             panelX + 22.0f, rowY + 10.0f, 2,
                             255, 255, 255);

        // Item name.
        BitmapFont::drawText(renderer, item.name,
                             panelX + 50.0f, rowY + 10.0f, 2,
                             230, 230, 230);

        // Cost + owned count on second line.
        const std::string costStr = std::to_string(item.cost) + " GOLD";
        Uint8 r = canAfford ? 255 : 220;
        Uint8 g = canAfford ? 215 : 90;
        Uint8 b = canAfford ? 90  : 90;
        BitmapFont::drawText(renderer, costStr,
                             panelX + 50.0f, rowY + 36.0f, 2,
                             r, g, b);

        // Owned count on the right of the row (always visible).
        const std::string ownedStr =
            "OWNED: " + std::to_string(m_purchaseCounts[i]);
        const int ownedW = BitmapFont::measureText(ownedStr, 1);
        BitmapFont::drawText(renderer, ownedStr,
                             panelX + panelW - ownedW - 20.0f,
                             rowY + 40.0f, 1,
                             200, 220, 200);

        rowY += rowHeight;
    }
}
