#ifndef RIFTROGUE_VECTOR2_H
#define RIFTROGUE_VECTOR2_H

class Vector2
{
public:
    float x;
    float y;

public:
    Vector2();
    Vector2(float xValue, float yValue);

    float length() const;
    float lengthSquared() const;
    float distanceTo(const Vector2& other) const;
    float distanceSquaredTo(const Vector2& other) const;
    Vector2 normalized() const;
    bool isZero() const;

    Vector2 operator+(const Vector2& other) const;
    Vector2 operator-(const Vector2& other) const;
    Vector2 operator*(float scalar) const;
    Vector2 operator-() const;

    Vector2& operator+=(const Vector2& other);
    Vector2& operator-=(const Vector2& other);
};

#endif
