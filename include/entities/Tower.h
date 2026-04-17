#ifndef RIFTROGUE_TOWER_H
#define RIFTROGUE_TOWER_H

#include "entities/Unit.h"

class Tower : public Unit
{
public:
    Tower();
    Tower(const Vector2& position,
          Team team,
          const Stats& stats,
          float attackRadius);

    virtual ~Tower() = default;

    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) const override;

    float getAttackRadius() const;
    void setAttackRadius(float attackRadius);

    bool isTargetInRange(const Unit* target) const;

    // Keep firing at one target until it dies or leaves range rather
    // than re-picking every frame.
    void setCurrentTarget(Unit* target);
    Unit* getCurrentTarget() const;
    void clearCurrentTarget();

    bool canKeepTarget(const Unit* target) const;

private:
    float m_attackRadius;
    Unit* m_currentTarget;
};

#endif
