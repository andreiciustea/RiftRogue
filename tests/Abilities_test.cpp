#include "TestHarness.h"

#include "data/GameConstants.h"
#include "data/Stats.h"
#include "entities/Champion.h"

namespace
{
    Champion makeTestChampion()
    {
        Stats s;
        s.maxHealth      = 500.0f;
        s.currentHealth  = 500.0f;
        s.maxMana        = 280.0f;
        s.currentMana    = 280.0f;
        s.attackDamage   = 50.0f;
        s.attackRange    = 150.0f;
        s.attackCooldown = 0.8f;
        s.moveSpeed      = 300.0f;
        s.armor          = 20.0f;
        return Champion(Vector2(0, 0), Team::Blue, s, true);
    }
}

// Q - Power Bolt

TEST(AbilityQ, ReadyAtStart)
{
    Champion c = makeTestChampion();
    ASSERT_TRUE(c.canCastQ());
    ASSERT_FLOAT_NEAR(0.0f, c.getCooldownQ(), 1e-5f);
}

TEST(AbilityQ, SuccessSpendsManaAndStartsCooldown)
{
    Champion c = makeTestChampion();
    const float manaBefore = c.getStats().currentMana;

    ASSERT_TRUE(c.tryCastQ());
    ASSERT_FLOAT_NEAR(manaBefore - GameConstants::kAbilityQManaCost,
                      c.getStats().currentMana, 1e-3f);
    ASSERT_FLOAT_NEAR(GameConstants::kAbilityQCooldown, c.getCooldownQ(), 1e-3f);
    ASSERT_FALSE(c.canCastQ());
}

TEST(AbilityQ, FailsWhenOnCooldown)
{
    Champion c = makeTestChampion();
    c.tryCastQ();
    ASSERT_FALSE(c.tryCastQ());
}

TEST(AbilityQ, FailsWhenLowOnMana)
{
    Champion c = makeTestChampion();
    c.getStats().currentMana = 10.0f;
    ASSERT_FALSE(c.tryCastQ());
}

TEST(AbilityQ, FailsWhenDead)
{
    Champion c = makeTestChampion();
    c.takeDamage(99999.0f);
    ASSERT_FALSE(c.canCastQ());
    ASSERT_FALSE(c.tryCastQ());
}

TEST(AbilityQ, CooldownTicksDown)
{
    Champion c = makeTestChampion();
    c.tryCastQ();
    const float cdStart = c.getCooldownQ();

    c.update(0.5f);
    ASSERT_TRUE(c.getCooldownQ() < cdStart);

    c.update(10.0f);
    ASSERT_FLOAT_NEAR(0.0f, c.getCooldownQ(), 1e-3f);
    ASSERT_TRUE(c.canCastQ());
}

// E - Battle Surge

TEST(AbilityE, CastAppliesStatBonuses)
{
    Champion c = makeTestChampion();
    const float speedBefore = c.getStats().moveSpeed;
    const float dmgBefore   = c.getStats().attackDamage;

    ASSERT_TRUE(c.tryCastE());
    ASSERT_TRUE(c.isBattleSurgeActive());
    ASSERT_FLOAT_NEAR(speedBefore + GameConstants::kBattleSurgeMoveBonus,
                      c.getStats().moveSpeed, 1e-3f);
    ASSERT_FLOAT_NEAR(dmgBefore + GameConstants::kBattleSurgeDamageBonus,
                      c.getStats().attackDamage, 1e-3f);
}

TEST(AbilityE, ExpirationRestoresStats)
{
    Champion c = makeTestChampion();
    const float speedBefore = c.getStats().moveSpeed;
    const float dmgBefore   = c.getStats().attackDamage;

    c.tryCastE();
    c.update(GameConstants::kBattleSurgeDuration + 0.1f);

    ASSERT_FALSE(c.isBattleSurgeActive());
    ASSERT_FLOAT_NEAR(speedBefore, c.getStats().moveSpeed, 1e-3f);
    ASSERT_FLOAT_NEAR(dmgBefore, c.getStats().attackDamage, 1e-3f);
}

TEST(AbilityE, FailsWhenLowOnMana)
{
    Champion c = makeTestChampion();
    c.getStats().currentMana = 5.0f;
    ASSERT_FALSE(c.tryCastE());
    ASSERT_FALSE(c.isBattleSurgeActive());
}

TEST(AbilityE, DoubleCastReappliesCleanly)
{
    Champion c = makeTestChampion();
    c.tryCastE();
    const float speedAfterFirst = c.getStats().moveSpeed;

    c.update(GameConstants::kAbilityECooldown + 0.1f);
    c.getStats().currentMana = c.getStats().maxMana;

    ASSERT_TRUE(c.tryCastE());
    ASSERT_FLOAT_NEAR(speedAfterFirst, c.getStats().moveSpeed, 1e-3f);
}

// Mana regen

TEST(ManaRegen, IncreasesOverTime)
{
    Champion c = makeTestChampion();
    c.getStats().currentMana = 100.0f;

    c.update(1.0f);
    ASSERT_FLOAT_NEAR(
        100.0f + GameConstants::kChampionManaRegenPerSecond,
        c.getStats().currentMana, 1e-3f);
}

TEST(ManaRegen, ClampsAtMaxMana)
{
    Champion c = makeTestChampion();
    c.update(10.0f);
    ASSERT_FLOAT_NEAR(c.getStats().maxMana, c.getStats().currentMana, 1e-3f);
}

// Death and respawn

TEST(Champion, DeathTriggersRespawn)
{
    Champion c = makeTestChampion();
    c.takeDamage(9999.0f);

    ASSERT_FALSE(c.isAlive());
    ASSERT_TRUE(c.isRespawning());
    ASSERT_TRUE(c.getRespawnTimeRemaining() > 0.0f);
}

TEST(Champion, RespawnClearsBattleSurge)
{
    Champion c = makeTestChampion();
    c.tryCastE();
    ASSERT_TRUE(c.isBattleSurgeActive());

    c.takeDamage(9999.0f);
    c.respawnNow();

    ASSERT_FALSE(c.isBattleSurgeActive());
    ASSERT_FLOAT_NEAR(300.0f, c.getStats().moveSpeed, 1e-3f);
    ASSERT_FLOAT_NEAR(50.0f, c.getStats().attackDamage, 1e-3f);
}

TEST(Champion, RespawnClearsCooldowns)
{
    Champion c = makeTestChampion();
    c.tryCastQ();
    c.tryCastE();

    c.takeDamage(9999.0f);
    c.respawnNow();

    ASSERT_FLOAT_NEAR(0.0f, c.getCooldownQ(), 1e-3f);
    ASSERT_FLOAT_NEAR(0.0f, c.getCooldownE(), 1e-3f);
}

// Gold

TEST(Champion, AddGoldIncrements)
{
    Champion c = makeTestChampion();
    c.addGold(100);
    c.addGold(50);
    ASSERT_EQ(150, c.getGold());
}

TEST(Champion, SpendGoldReducesBalanceAndReturnsTrue)
{
    Champion c = makeTestChampion();
    c.addGold(100);
    ASSERT_TRUE(c.spendGold(40));
    ASSERT_EQ(60, c.getGold());
}

TEST(Champion, SpendGoldFailsIfInsufficient)
{
    Champion c = makeTestChampion();
    c.addGold(50);
    ASSERT_FALSE(c.spendGold(100));
    ASSERT_EQ(50, c.getGold());
}

TEST(Champion, AddGoldIgnoresNegative)
{
    Champion c = makeTestChampion();
    c.addGold(100);
    c.addGold(-50);
    ASSERT_EQ(100, c.getGold());
}
