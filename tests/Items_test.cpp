#include "TestHarness.h"

#include "data/Items.h"
#include "data/Stats.h"
#include "entities/Champion.h"
#include "systems/Shop.h"

namespace
{
    Champion makeTestChampion()
    {
        Stats s;
        s.maxHealth      = 500.0f;
        s.currentHealth  = 500.0f;
        s.maxMana        = 100.0f;
        s.currentMana    = 100.0f;
        s.attackDamage   = 50.0f;
        s.attackRange    = 150.0f;
        s.attackCooldown = 0.8f;
        s.moveSpeed      = 300.0f;
        s.armor          = 10.0f;
        return Champion(Vector2(0, 0), Team::Blue, s, true);
    }
}

// Catalog

TEST(Items, CatalogHasFourItems)
{
    auto items = getShopItems();
    ASSERT_EQ(static_cast<std::size_t>(4), items.size());
}

TEST(Items, AllItemsHaveNameAndPositiveCost)
{
    auto items = getShopItems();
    for (const auto& it : items)
    {
        ASSERT_FALSE(it.name.empty());
        ASSERT_TRUE(it.cost > 0);
    }
}

// Per-item effects

TEST(Items, SharpenedBladeAdds25Damage)
{
    auto items = getShopItems();
    Champion c = makeTestChampion();
    const float before = c.getStats().attackDamage;

    items[0].apply(c);
    ASSERT_FLOAT_NEAR(before + 25.0f, c.getStats().attackDamage, 1e-3f);
}

TEST(Items, VitalityCharmAdds150MaxHpAndHeals)
{
    auto items = getShopItems();
    Champion c = makeTestChampion();
    c.takeDamage(200.0f);
    const float hpBefore  = c.getStats().currentHealth;
    const float maxBefore = c.getStats().maxHealth;

    items[1].apply(c);
    ASSERT_FLOAT_NEAR(maxBefore + 150.0f, c.getStats().maxHealth, 1e-3f);
    ASSERT_FLOAT_NEAR(hpBefore + 150.0f, c.getStats().currentHealth, 1e-3f);
}

TEST(Items, HasteBootsReducesAttackCooldown)
{
    auto items = getShopItems();
    Champion c = makeTestChampion();
    const float before = c.getStats().attackCooldown;

    items[2].apply(c);
    ASSERT_FLOAT_NEAR(before - 0.10f, c.getStats().attackCooldown, 1e-3f);
}

TEST(Items, HasteBootsRespectsFloor)
{
    // Stacking many times should clamp at the configured minimum.
    auto items = getShopItems();
    Champion c = makeTestChampion();
    for (int i = 0; i < 100; ++i) items[2].apply(c);

    ASSERT_TRUE(c.getStats().attackCooldown >= 0.2f - 1e-3f);
}

TEST(Items, SwiftBootsAdds50MoveSpeed)
{
    auto items = getShopItems();
    Champion c = makeTestChampion();
    const float before = c.getStats().moveSpeed;

    items[3].apply(c);
    ASSERT_FLOAT_NEAR(before + 50.0f, c.getStats().moveSpeed, 1e-3f);
}

TEST(Items, StacksAdditively)
{
    auto items = getShopItems();
    Champion c = makeTestChampion();
    const float before = c.getStats().attackDamage;

    items[0].apply(c);
    items[0].apply(c);
    items[0].apply(c);
    ASSERT_FLOAT_NEAR(before + 75.0f, c.getStats().attackDamage, 1e-3f);
}

// Shop purchase flow

TEST(Shop, InitiallyClosed)
{
    Shop s;
    ASSERT_FALSE(s.isOpen());
}

TEST(Shop, ToggleOpensAndCloses)
{
    Shop s;
    s.toggle(); ASSERT_TRUE(s.isOpen());
    s.toggle(); ASSERT_FALSE(s.isOpen());
}

TEST(Shop, BuyFailsWhileClosed)
{
    Shop s;
    Champion c = makeTestChampion();
    c.addGold(9999);

    ASSERT_FALSE(s.tryBuyItem(c, 0));
    ASSERT_EQ(9999, c.getGold());
}

TEST(Shop, BuyFailsIfBroke)
{
    Shop s;
    s.toggle();
    Champion c = makeTestChampion();
    ASSERT_FALSE(s.tryBuyItem(c, 0));
}

TEST(Shop, BuyDeductsGoldAndAppliesEffect)
{
    Shop s;
    s.toggle();
    Champion c = makeTestChampion();
    c.addGold(1000);

    const float dmgBefore = c.getStats().attackDamage;
    ASSERT_TRUE(s.tryBuyItem(c, 0));

    ASSERT_EQ(600, c.getGold());
    ASSERT_FLOAT_NEAR(dmgBefore + 25.0f, c.getStats().attackDamage, 1e-3f);
}

TEST(Shop, OwnedCountIncrements)
{
    Shop s;
    s.toggle();
    Champion c = makeTestChampion();
    c.addGold(10000);

    s.tryBuyItem(c, 1);
    s.tryBuyItem(c, 1);
    ASSERT_EQ(2, s.getPurchaseCounts()[1]);
}

TEST(Shop, OutOfRangeSlotRejected)
{
    Shop s;
    s.toggle();
    Champion c = makeTestChampion();
    c.addGold(10000);

    ASSERT_FALSE(s.tryBuyItem(c, -1));
    ASSERT_FALSE(s.tryBuyItem(c, 99));
    ASSERT_EQ(10000, c.getGold());
}

TEST(Shop, ResetClearsStateAndCounts)
{
    Shop s;
    s.toggle();
    Champion c = makeTestChampion();
    c.addGold(10000);
    s.tryBuyItem(c, 0);

    s.reset();
    ASSERT_FALSE(s.isOpen());
    ASSERT_EQ(0, s.getPurchaseCounts()[0]);
}
