#ifndef RIFTROGUE_MINION_H
#define RIFTROGUE_MINION_H

#include "data/GameplayTypes.h"
#include "entities/Unit.h"
#include "utils/Vector2.h"

class Minion : public Unit
{
public:
    Minion();
    Minion(const Vector2& position,
           Team team,
           const Stats& stats,
           MinionRole role,
           const Vector2& laneDirection);

    virtual ~Minion() = default;

    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) const override;

    void setLaneDirection(const Vector2& laneDirection);
    Vector2 getLaneDirection() const;

    MinionRole getRole() const;
    bool isMelee() const;
    bool isCaster() const;
    bool isSiege() const;
    bool usesProjectileAttack() const;

    void setAdvancing(bool advancing);
    bool isAdvancing() const;

    void setBehaviorState(MinionState state);
    MinionState getBehaviorState() const;

    void setFormationOffset(float yOffset);
    float getFormationOffset() const;

    void setDesiredPosition(const Vector2& desiredPosition);
    Vector2 getDesiredPosition() const;

    void setCurrentTarget(Unit* target);
    Unit* getCurrentTarget() const;
    void clearCurrentTarget();

    bool canKeepTarget(Unit* target) const;

    int getGoldValue() const;

    void setWaveId(int waveId);
    int getWaveId() const;
    bool isSameWaveAs(const Minion& other) const;

private:
    void advanceAlongLane(float deltaTime);
    void moveTowardDesiredPosition(float deltaTime);

private:
    MinionRole m_role;
    Vector2 m_laneDirection;
    bool m_isAdvancing;

    MinionState m_behaviorState;
    float m_formationYOffset;
    Vector2 m_desiredPosition;
    Unit* m_currentTarget;
    int m_waveId;
};

#endif
