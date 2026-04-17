#include "utils/Vector2.h"

#include <cmath>

#include "data/GameConstants.h"

Vector2::Vector2()
    : x(0.0f), y(0.0f)
{
}

Vector2::Vector2(float xValue, float yValue)
    : x(xValue), y(yValue)
{
}

float Vector2::length() const
{
    return std::sqrt((x * x) + (y * y));
}

float Vector2::lengthSquared() const
{
    return (x * x) + (y * y);
}

float Vector2::distanceTo(const Vector2& other) const
{
    const float dx = other.x - x;
    const float dy = other.y - y;
    return std::sqrt((dx * dx) + (dy * dy));
}

float Vector2::distanceSquaredTo(const Vector2& other) const
{
    const float dx = other.x - x;
    const float dy = other.y - y;
    return (dx * dx) + (dy * dy);
}

Vector2 Vector2::normalized() const
{
    const float len = length();

    // Use an epsilon comparison instead of exact-zero: two perfectly
    // overlapping unit centers would otherwise still hit the divide.
    if (len < GameConstants::kVectorEpsilon)
    {
        return Vector2(0.0f, 0.0f);
    }

    const float invLen = 1.0f / len;
    return Vector2(x * invLen, y * invLen);
}

bool Vector2::isZero() const
{
    return lengthSquared() < (GameConstants::kVectorEpsilon * GameConstants::kVectorEpsilon);
}

Vector2 Vector2::operator+(const Vector2& other) const
{
    return Vector2(x + other.x, y + other.y);
}

Vector2 Vector2::operator-(const Vector2& other) const
{
    return Vector2(x - other.x, y - other.y);
}

Vector2 Vector2::operator*(float scalar) const
{
    return Vector2(x * scalar, y * scalar);
}

Vector2 Vector2::operator-() const
{
    return Vector2(-x, -y);
}

Vector2& Vector2::operator+=(const Vector2& other)
{
    x += other.x;
    y += other.y;
    return *this;
}

Vector2& Vector2::operator-=(const Vector2& other)
{
    x -= other.x;
    y -= other.y;
    return *this;
}
