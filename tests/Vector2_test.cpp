#include "TestHarness.h"

#include "utils/Vector2.h"

TEST(Vector2, DefaultConstructionIsZero)
{
    Vector2 v;
    ASSERT_FLOAT_NEAR(0.0f, v.x, 1e-6f);
    ASSERT_FLOAT_NEAR(0.0f, v.y, 1e-6f);
}

TEST(Vector2, ValueConstruction)
{
    Vector2 v(3.0f, 4.0f);
    ASSERT_FLOAT_NEAR(3.0f, v.x, 1e-6f);
    ASSERT_FLOAT_NEAR(4.0f, v.y, 1e-6f);
}

TEST(Vector2, LengthOf3_4_Is5)
{
    Vector2 v(3.0f, 4.0f);
    ASSERT_FLOAT_NEAR(5.0f, v.length(), 1e-5f);
}

TEST(Vector2, LengthSquaredMatchesLengthSquared)
{
    Vector2 v(3.0f, 4.0f);
    ASSERT_FLOAT_NEAR(25.0f, v.lengthSquared(), 1e-5f);
}

TEST(Vector2, NormalizedUnitLength)
{
    Vector2 v(3.0f, 4.0f);
    Vector2 n = v.normalized();
    ASSERT_FLOAT_NEAR(1.0f, n.length(), 1e-5f);
}

TEST(Vector2, NormalizedZeroReturnsZero)
{
    // Zero-length input must not return NaN.
    Vector2 v(0.0f, 0.0f);
    Vector2 n = v.normalized();
    ASSERT_FLOAT_NEAR(0.0f, n.x, 1e-6f);
    ASSERT_FLOAT_NEAR(0.0f, n.y, 1e-6f);
}

TEST(Vector2, IsZero)
{
    ASSERT_TRUE(Vector2(0.0f, 0.0f).isZero());
    ASSERT_FALSE(Vector2(0.1f, 0.0f).isZero());
}

TEST(Vector2, Addition)
{
    Vector2 a(1.0f, 2.0f);
    Vector2 b(3.0f, 4.0f);
    Vector2 c = a + b;
    ASSERT_FLOAT_NEAR(4.0f, c.x, 1e-6f);
    ASSERT_FLOAT_NEAR(6.0f, c.y, 1e-6f);
}

TEST(Vector2, Subtraction)
{
    Vector2 a(5.0f, 7.0f);
    Vector2 b(2.0f, 3.0f);
    Vector2 c = a - b;
    ASSERT_FLOAT_NEAR(3.0f, c.x, 1e-6f);
    ASSERT_FLOAT_NEAR(4.0f, c.y, 1e-6f);
}

TEST(Vector2, ScalarMultiply)
{
    Vector2 v(2.0f, 3.0f);
    Vector2 s = v * 5.0f;
    ASSERT_FLOAT_NEAR(10.0f, s.x, 1e-6f);
    ASSERT_FLOAT_NEAR(15.0f, s.y, 1e-6f);
}

TEST(Vector2, Negate)
{
    Vector2 v(2.0f, -3.0f);
    Vector2 n = -v;
    ASSERT_FLOAT_NEAR(-2.0f, n.x, 1e-6f);
    ASSERT_FLOAT_NEAR(3.0f, n.y, 1e-6f);
}

TEST(Vector2, DistanceTo)
{
    Vector2 a(0.0f, 0.0f);
    Vector2 b(3.0f, 4.0f);
    ASSERT_FLOAT_NEAR(5.0f, a.distanceTo(b), 1e-5f);
    ASSERT_FLOAT_NEAR(5.0f, b.distanceTo(a), 1e-5f);
}
