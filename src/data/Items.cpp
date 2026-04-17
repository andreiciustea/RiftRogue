#include "data/Items.h"

#include <algorithm>

#include "data/GameConstants.h"

std::vector<Item> getShopItems()
{
    return {
        // Flat damage.
        {
            "SHARPENED BLADE",
            400,
            [](Champion& c) {
                c.getStats().attackDamage += 25.0f;
            }
        },

        // Max HP. Heal by the increase so buying at low HP isn't a trap.
        {
            "VITALITY CHARM",
            350,
            [](Champion& c) {
                c.getStats().maxHealth += 150.0f;
                c.heal(150.0f);
            }
        },

        // Attack speed (smaller cooldown). Clamped to a floor to stop
        // runaway stacking.
        {
            "HASTE BOOTS",
            300,
            [](Champion& c) {
                c.getStats().attackCooldown = std::max(
                    GameConstants::kMinimumAttackCooldown,
                    c.getStats().attackCooldown - 0.10f);
            }
        },

        // Movement speed.
        {
            "SWIFT BOOTS",
            250,
            [](Champion& c) {
                c.getStats().moveSpeed += 50.0f;
            }
        },
    };
}
