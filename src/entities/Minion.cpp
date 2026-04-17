#include "entities/Minion.h"

#include <algorithm>

#include "data/GameConstants.h"

namespace
{
    // Resolve the body size for a given role before the base constructor
    // uses it. Keeps size-dependent state (bounds, desired position) correct
    // at construction time.
    float sizeForRole(MinionRole role)
    {
        switch (role)
        {
        case MinionRole::Caster: return GameConstants::kCasterMinionSize;
        case MinionRole::Siege:  return GameConstants::kSiegeMinionSize;
        case MinionRole::Melee:
        default:                 return GameConstants::kMeleeMinionSize;
        }
    }
}

Minion::Minion()
    : Unit(),
      m_role(MinionRole::Melee),
      m_laneDirection(1.0f, 0.0f),
      m_isAdvancing(true),
      m_behaviorState(MinionState::Advancing),
      m_formationYOffset(0.0f),
      m_desiredPosition(0.0f, 0.0f),
      m_currentTarget(nullptr),
      m_waveId(-1)
{
    m_unitType = UnitType::Minion;
    m_width = GameConstants::kMeleeMinionSize;
    m_height = GameConstants::kMeleeMinionSize;
}

Minion::Minion(const Vector2& position,
               Team team,
               const Stats& stats,
               MinionRole role,
               const Vector2& laneDirection)
    // Pass the role-correct size straight to Unit so bounds/center are
    // accurate from construction onwards. No post-hoc m_width/m_height patch.
    : Unit(position, sizeForRole(role), sizeForRole(role), team, UnitType::Minion, stats),
      m_role(role),
      m_laneDirection(laneDirection.normalized()),
      m_isAdvancing(true),
      m_behaviorState(MinionState::Advancing),
      m_formationYOffset(0.0f),
      m_desiredPosition(position),
      m_currentTarget(nullptr),
      m_waveId(-1)
{
}

void Minion::update(float deltaTime)
{
    Unit::update(deltaTime);

    if (!isAlive())
    {
        return;
    }

    if (m_isAdvancing)
    {
        advanceAlongLane(deltaTime);
    }
    else
    {
        moveTowardDesiredPosition(deltaTime);
    }
}

void Minion::render(SDL_Renderer* renderer) const
{
    if (!m_active || renderer == nullptr)
    {
        return;
    }

    SDL_FRect body = getBounds();

    if (m_team == Team::Blue)
    {
        if (m_role == MinionRole::Melee)
        {
            SDL_SetRenderDrawColor(renderer, 70, 120, 220, 255);
        }
        else if (m_role == MinionRole::Caster)
        {
            SDL_SetRenderDrawColor(renderer, 140, 190, 255, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 100, 170, 255, 255);
        }
    }
    else if (m_team == Team::Red)
    {
        if (m_role == MinionRole::Melee)
        {
            SDL_SetRenderDrawColor(renderer, 220, 90, 90, 255);
        }
        else if (m_role == MinionRole::Caster)
        {
            SDL_SetRenderDrawColor(renderer, 255, 170, 170, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 255, 185, 110, 255);
        }
    }
    else
    {
        SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
    }

    SDL_RenderFillRectF(renderer, &body);

    if (m_role == MinionRole::Siege)
    {
        SDL_SetRenderDrawColor(renderer, 245, 245, 245, 255);
        SDL_RenderDrawRectF(renderer, &body);
    }

    // Health bar
    const float barWidth = m_width;
    const float barHeight = 5.0f;
    const float barX = m_position.x;
    const float barY = m_position.y - 8.0f;

    SDL_FRect backgroundBar{ barX, barY, barWidth, barHeight };
    SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
    SDL_RenderFillRectF(renderer, &backgroundBar);

    float healthPercent = 0.0f;
    if (m_stats.maxHealth > 0.0f)
    {
        healthPercent = m_stats.currentHealth / m_stats.maxHealth;
    }

    healthPercent = std::clamp(healthPercent, 0.0f, 1.0f);

    SDL_FRect healthBar{
        barX,
        barY,
        barWidth * healthPercent,
        barHeight
    };

    SDL_SetRenderDrawColor(renderer, 50, 220, 80, 255);
    SDL_RenderFillRectF(renderer, &healthBar);
}

void Minion::setLaneDirection(const Vector2& laneDirection)
{
    m_laneDirection = laneDirection.normalized();
}

Vector2 Minion::getLaneDirection() const
{
    return m_laneDirection;
}

MinionRole Minion::getRole() const
{
    return m_role;
}

bool Minion::isMelee() const
{
    return m_role == MinionRole::Melee;
}

bool Minion::isCaster() const
{
    return m_role == MinionRole::Caster;
}

bool Minion::isSiege() const
{
    return m_role == MinionRole::Siege;
}

bool Minion::usesProjectileAttack() const
{
    return m_role == MinionRole::Caster || m_role == MinionRole::Siege;
}

void Minion::setAdvancing(bool advancing)
{
    m_isAdvancing = advancing;
}

bool Minion::isAdvancing() const
{
    return m_isAdvancing;
}

void Minion::setBehaviorState(MinionState state)
{
    m_behaviorState = state;
}

MinionState Minion::getBehaviorState() const
{
    return m_behaviorState;
}

void Minion::setFormationOffset(float yOffset)
{
    m_formationYOffset = yOffset;
}

float Minion::getFormationOffset() const
{
    return m_formationYOffset;
}

void Minion::setDesiredPosition(const Vector2& desiredPosition)
{
    m_desiredPosition = desiredPosition;
}

Vector2 Minion::getDesiredPosition() const
{
    return m_desiredPosition;
}

void Minion::setCurrentTarget(Unit* target)
{
    m_currentTarget = target;
}

Unit* Minion::getCurrentTarget() const
{
    return m_currentTarget;
}

void Minion::clearCurrentTarget()
{
    m_currentTarget = nullptr;
}

bool Minion::canKeepTarget(Unit* target) const
{
    if (target == nullptr)
    {
        return false;
    }

    if (!isAlive() || !target->isAlive())
    {
        return false;
    }

    if (target->getTeam() == getTeam())
    {
        return false;
    }

    const float keepRange = m_stats.attackRange + GameConstants::kTargetKeepRangeBonus;
    return getCenter().distanceTo(target->getCenter()) <= keepRange;
}

int Minion::getGoldValue() const
{
    if (isMelee())
    {
        return 21;
    }

    if (isCaster())
    {
        return 14;
    }

    return 60;
}

void Minion::setWaveId(int waveId)
{
    m_waveId = waveId;
}

int Minion::getWaveId() const
{
    return m_waveId;
}

bool Minion::isSameWaveAs(const Minion& other) const
{
    return m_waveId == other.m_waveId;
}

void Minion::advanceAlongLane(float deltaTime)
{
    const Vector2 velocity = m_laneDirection * m_stats.moveSpeed;
    m_position += velocity * deltaTime;
}

void Minion::moveTowardDesiredPosition(float deltaTime)
{
    const Vector2 toDesired = m_desiredPosition - m_position;
    const float distance = toDesired.length();

    // Already at destination; avoid divide-by-zero and pointless work.
    if (distance < 1.0f)
    {
        return;
    }

    const Vector2 direction = toDesired.normalized();

    float localSpeed = m_stats.moveSpeed * GameConstants::kFormationSpeedMultiplier;
    if (m_behaviorState == MinionState::Repositioning)
    {
        localSpeed = m_stats.moveSpeed * GameConstants::kRepositioningSpeedMultiplier;
    }

    // Clamp the step to the remaining distance. Without this, a fast minion
    // with a short remaining gap would jump past its target and the frame
    // after it would turn 180 and jump back, producing visible jitter.
    const float step = std::min(distance, localSpeed * deltaTime);
    m_position += direction * step;
}
