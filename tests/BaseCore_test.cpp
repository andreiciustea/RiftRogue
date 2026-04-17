#include "TestHarness.h"

#include "data/Stats.h"
#include "entities/BaseCore.h"

namespace
{
    BaseCore makeBase(float hp, float armor)
    {
        Stats s;
        s.maxHealth = hp;
        s.currentHealth = hp;
        s.armor = armor;
        return BaseCore(Vector2(0, 0), Team::Blue, s);
    }
}

TEST(BaseCore, DefaultNotAttackable)
{
    BaseCore b = makeBase(1000.0f, 0.0f);
    ASSERT_FALSE(b.isAttackable());
}

TEST(BaseCore, SetAttackableToggles)
{
    BaseCore b = makeBase(1000.0f, 0.0f);
    b.setAttackable(true);
    ASSERT_TRUE(b.isAttackable());
    b.setAttackable(false);
    ASSERT_FALSE(b.isAttackable());
}

TEST(BaseCore, AliveAtStart)
{
    BaseCore b = makeBase(1000.0f, 0.0f);
    ASSERT_TRUE(b.isAlive());
    ASSERT_FALSE(b.isDestroyed());
}

TEST(BaseCore, DestroyedAfterFatalDamage)
{
    BaseCore b = makeBase(100.0f, 0.0f);
    b.setAttackable(true);
    b.takeDamage(9999.0f);
    ASSERT_FALSE(b.isAlive());
    ASSERT_TRUE(b.isDestroyed());
}

TEST(BaseCore, TakesDamageLikeAnyUnit)
{
    BaseCore b = makeBase(1000.0f, 40.0f);
    // 200 raw * (100 / 140) ~ 142.9 damage.
    b.takeDamage(200.0f);
    ASSERT_FLOAT_NEAR(1000.0f - (200.0f * 100.0f / 140.0f),
                      b.getStats().currentHealth, 1e-2f);
}
