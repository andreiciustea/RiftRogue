#ifndef RIFTROGUE_BASECORE_H
#define RIFTROGUE_BASECORE_H

#include "entities/Unit.h"

class BaseCore : public Unit
{
public:
    BaseCore();
    BaseCore(const Vector2& position,
             Team team,
             const Stats& stats);

    virtual ~BaseCore() = default;

    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) const override;

    bool isDestroyed() const;

    // A base is only a valid target once all of its team's towers have
    // fallen. Game refreshes this each frame.
    void setAttackable(bool attackable);
    bool isAttackable() const;

private:
    bool m_isAttackable;
};

#endif
