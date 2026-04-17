#include "TestHarness.h"

#include "entities/Unit.h"
#include "data/Stats.h"

// Damage/armor/cooldown behaviour on the shared Unit base class.

namespace
{
    Unit makeUnit(float maxHp, float armor)
    {
        Stats s;
        s.maxHealth = maxHp;
        s.currentHealth = maxHp;
        s.armor = armor;
        return Unit(Vector2(0, 0), 20, 20, Team::Blue, UnitType::Unknown, s);
    }
}

TEST(UnitDamage, ZeroArmorAppliesRawDamage)
{
    Unit u = makeUnit(500.0f, 0.0f);
    u.takeDamage(100.0f);
    ASSERT_FLOAT_NEAR(400.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, ArmorReducesDamage)
{
    // 100 * (100 / (100 + 100)) = 50 final damage.
    Unit u = makeUnit(500.0f, 100.0f);
    u.takeDamage(100.0f);
    ASSERT_FLOAT_NEAR(450.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, HugeArmorFloorsAtOneDamage)
{
    Unit u = makeUnit(500.0f, 1000000.0f);
    u.takeDamage(100.0f);
    ASSERT_FLOAT_NEAR(499.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, NegativeArmorTreatedAsZero)
{
    Unit u = makeUnit(500.0f, -50.0f);
    u.takeDamage(100.0f);
    ASSERT_FLOAT_NEAR(400.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, LethalDamageKillsUnit)
{
    Unit u = makeUnit(50.0f, 0.0f);
    u.takeDamage(100.0f);
    ASSERT_FALSE(u.isAlive());
    ASSERT_FLOAT_NEAR(0.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, DeadUnitIgnoresFurtherDamage)
{
    Unit u = makeUnit(50.0f, 0.0f);
    u.takeDamage(100.0f);
    u.takeDamage(999.0f);
    ASSERT_FLOAT_NEAR(0.0f, u.getStats().currentHealth, 1e-3f);
    ASSERT_FALSE(u.isAlive());
}

TEST(UnitDamage, ZeroOrNegativeRawDamageNoOp)
{
    Unit u = makeUnit(500.0f, 0.0f);
    u.takeDamage(0.0f);
    u.takeDamage(-100.0f);
    ASSERT_FLOAT_NEAR(500.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, AttackerRecordedAsLastDamager)
{
    Unit attacker = makeUnit(500.0f, 0.0f);
    Unit victim   = makeUnit(500.0f, 0.0f);

    victim.takeDamage(50.0f, &attacker);
    ASSERT_EQ(&attacker, victim.getLastDamager());
}

TEST(UnitDamage, NullAttackerLeavesLastDamagerUnchanged)
{
    // Damage without an attacker pointer must not clobber a previously
    // recorded damager. Matters for correct kill attribution.
    Unit attacker = makeUnit(500.0f, 0.0f);
    Unit victim   = makeUnit(500.0f, 0.0f);

    victim.takeDamage(10.0f, &attacker);
    victim.takeDamage(10.0f, nullptr);
    ASSERT_EQ(&attacker, victim.getLastDamager());
}

TEST(UnitDamage, HealClampsAtMaxHealth)
{
    Unit u = makeUnit(500.0f, 0.0f);
    u.takeDamage(100.0f);
    u.heal(1000.0f);
    ASSERT_FLOAT_NEAR(500.0f, u.getStats().currentHealth, 1e-3f);
}

TEST(UnitDamage, AttackCooldownTicksDown)
{
    Unit u = makeUnit(500.0f, 0.0f);
    u.getStats().attackCooldown = 1.0f;
    u.resetAttackTimer();
    ASSERT_FALSE(u.canAttack());

    u.reduceAttackCooldown(0.6f);
    ASSERT_FALSE(u.canAttack());

    u.reduceAttackCooldown(0.5f);
    ASSERT_TRUE(u.canAttack());
}
