#include "systems/ChampionAIController.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "data/GameConstants.h"
#include "entities/Minion.h"

ChampionAIController::ChampionAIController()
    : m_isRetreating(false),
      m_holdTimer(0.0f),
      m_lastMode(Mode::Advance),
      m_wantsToCastQ(false),
      m_intendedQTarget(nullptr)
{
}

void ChampionAIController::reset()
{
    m_isRetreating = false;
    m_holdTimer = 0.0f;
    m_lastMode = Mode::Advance;
    m_wantsToCastQ = false;
    m_intendedQTarget = nullptr;
}

ChampionAIController::Mode ChampionAIController::getLastMode() const
{
    return m_lastMode;
}

void ChampionAIController::update(float deltaTime,
                                  Champion& self,
                                  Champion* player,
                                  const std::vector<Unit*>& activeUnits,
                                  const Lane& lane)
{
    // Reset per-frame ability intent.
    m_wantsToCastQ = false;
    m_intendedQTarget = nullptr;

    // Nothing to decide if we're dead/respawning.
    if (!self.isAlive())
    {
        self.stopMovement();
        self.clearCurrentTarget();
        return;
    }

    // Retreat hysteresis: enter at <35%, exit at >55% (from constants).
    float hpRatio = 1.0f;
    if (self.getStats().maxHealth > 0.0f)
    {
        hpRatio = self.getStats().currentHealth / self.getStats().maxHealth;
    }
    if (!m_isRetreating && hpRatio < GameConstants::kAIRetreatEnterRatio)
    {
        m_isRetreating = true;
    }
    else if (m_isRetreating && hpRatio > GameConstants::kAIRetreatExitRatio)
    {
        m_isRetreating = false;
    }

    // E: cast proactively when HP is low or the player is in range.
    // The threshold is independent of the retreat latch so E fires
    // before retreat kicks in.
    if (self.canCastE())
    {
        const bool lowHealth = (hpRatio < 0.60f);

        bool playerInRange = false;
        if (player != nullptr && player->isAlive())
        {
            const float d = self.getCenter().distanceTo(player->getCenter());
            playerInRange = (d <= self.getStats().attackRange + 50.0f);
        }

        if (lowHealth || playerInRange)
        {
            self.tryCastE();
        }
    }

    // Rule evaluation in priority order first rule that returns true wins.

    if (m_isRetreating)
    {
        if (evaluateRetreat(self, lane))
        {
            m_lastMode = Mode::Retreat;
            return;
        }
    }

    if (evaluateAttackPlayer(self, player, activeUnits))
    {
        m_lastMode = Mode::AttackPlayer;
        // Queue a Q at the player if it's up. Game reads the flag via
        // takeWantsToCastQ() right after this update.
        if (self.canCastQ())
        {
            m_wantsToCastQ = true;
            m_intendedQTarget = player;
        }
        return;
    }

    if (evaluateAttackMinion(self, activeUnits))
    {
        m_lastMode = Mode::AttackMinion;
        m_holdTimer = 0.0f;
        // Minion Q is lower-priority but still useful for wave clear.
        if (self.canCastQ())
        {
            m_wantsToCastQ = true;
            m_intendedQTarget = self.getCurrentTarget();
        }
        return;
    }

    if (evaluateHoldPosition(self, activeUnits, lane))
    {
        m_lastMode = Mode::HoldPosition;
        m_holdTimer += deltaTime;
        return;
    }

    evaluateAdvance(self, lane);
    m_lastMode = Mode::Advance;
    m_holdTimer = 0.0f;
}

// Rule 1: Retreat
bool ChampionAIController::evaluateRetreat(Champion& self, const Lane& lane)
{
    // Head back toward own base (red base = right side of the lane).
    const Vector2 basePos = lane.getRedBasePosition();
    const Vector2 selfCenter = self.getCenter();
    const Vector2 toBase = basePos - selfCenter;

    if (toBase.isZero())
    {
        self.stopMovement();
    }
    else
    {
        self.setMoveDirection(toBase);
    }

    // Drop the current target while retreating no kiting behaviour.
    self.clearCurrentTarget();

    return true;
}

// Rule 2: Attack the player
bool ChampionAIController::evaluateAttackPlayer(Champion& self,
                                                Champion* player,
                                                const std::vector<Unit*>& activeUnits)
{
    if (player == nullptr || !player->isAlive())
    {
        return false;
    }

    const Vector2 selfCenter = self.getCenter();
    const Vector2 playerCenter = player->getCenter();
    const float distance = selfCenter.distanceTo(playerCenter);

    const float aggroRange = self.getStats().attackRange
                           + GameConstants::kTargetAcquireRangeBonus;

    if (distance > aggroRange)
    {
        // Player out of reach don't aggress, let lower-priority rules
        // (minion farming, hold, advance) take over.
        return false;
    }

    // Only dive the player if no allied minion of theirs is close enough
    // to punish us. This prevents kamikaze runs into full enemy waves.
    const float allySupportDistance =
        distanceToNearestAllyMinion(*player, activeUnits);

    if (allySupportDistance < GameConstants::kAIPlayerDiveSupportRadius)
    {
        return false;
    }

    // Commit: set player as target and move to within attack range.
    self.setCurrentTarget(player);

    if (distance > self.getStats().attackRange * 0.85f)
    {
        // Close the gap.
        self.setMoveDirection(playerCenter - selfCenter);
    }
    else
    {
        // In range - stop and shoot.
        self.stopMovement();
    }

    return true;
}

// Rule 3: Attack an enemy minion
bool ChampionAIController::evaluateAttackMinion(Champion& self,
                                                const std::vector<Unit*>& activeUnits)
{
    const float acquireRange = self.getStats().attackRange
                             + GameConstants::kTargetAcquireRangeBonus;

    Unit* target = findNearestEnemyInRange(self, activeUnits, acquireRange);
    if (target == nullptr || target->getUnitType() != UnitType::Minion)
    {
        return false;
    }

    self.setCurrentTarget(target);

    const Vector2 selfCenter = self.getCenter();
    const Vector2 targetCenter = target->getCenter();
    const float distance = selfCenter.distanceTo(targetCenter);

    if (distance > self.getStats().attackRange * 0.9f)
    {
        // Edge of range step in slightly to ensure the shot lands.
        self.setMoveDirection(targetCenter - selfCenter);
    }
    else
    {
        // In range, stand still and fire.
        self.stopMovement();
    }

    return true;
}

// Rule 4: Hold position if ahead of friendly minion wave
bool ChampionAIController::evaluateHoldPosition(Champion& self,
                                                const std::vector<Unit*>& activeUnits,
                                                const Lane& /*lane*/)
{
    const Unit* ally = findNearestAllyMinion(self, activeUnits);
    if (ally == nullptr)
    {
        // No friendly minions alive let Advance run rather than freezing.
        return false;
    }

    const float dx = ally->getCenter().x - self.getCenter().x;

    // Red side advances leftward (decreasing x). If our ally is well
    // behind us, we've over-extended; stop and wait for them to catch up.
    if (dx > GameConstants::kAIMaxLeadDistance)
    {
        self.stopMovement();
        self.clearCurrentTarget();
        return true;
    }

    return false;
}

// Rule 5: Default, advance along the lane
void ChampionAIController::evaluateAdvance(Champion& self, const Lane& lane)
{
    // Red side marches toward decreasing x (blue base). Bias toward
    // lane-centre Y so the champion doesn't drift off the lane.
    const float laneCenterY = lane.getCenterY();
    const Vector2 selfCenter = self.getCenter();

    Vector2 moveDir(-1.0f, 0.0f);
    const float yError = laneCenterY - selfCenter.y;
    if (std::fabs(yError) > 8.0f)
    {
        moveDir.y = (yError > 0.0f) ? 0.3f : -0.3f;
    }

    self.setMoveDirection(moveDir);
    self.clearCurrentTarget();
}

// Helpers
Unit* ChampionAIController::findNearestEnemyInRange(
    const Champion& self,
    const std::vector<Unit*>& activeUnits,
    float range) const
{
    Unit* best = nullptr;
    float bestDistSq = std::numeric_limits<float>::max();
    const float rangeSq = range * range;

    const Vector2 selfCenter = self.getCenter();
    const Team selfTeam = self.getTeam();

    for (Unit* candidate : activeUnits)
    {
        if (candidate == nullptr || candidate == &self) continue;
        if (!candidate->isAlive())                      continue;
        if (candidate->getTeam() == selfTeam)           continue;
        if (candidate->getTeam() == Team::Neutral)      continue;

        const float distSq = selfCenter.distanceSquaredTo(candidate->getCenter());
        if (distSq <= rangeSq && distSq < bestDistSq)
        {
            bestDistSq = distSq;
            best = candidate;
        }
    }

    return best;
}

Unit* ChampionAIController::findNearestAllyMinion(
    const Champion& self,
    const std::vector<Unit*>& activeUnits) const
{
    Unit* best = nullptr;
    float bestDistSq = std::numeric_limits<float>::max();

    const Vector2 selfCenter = self.getCenter();
    const Team selfTeam = self.getTeam();

    for (Unit* candidate : activeUnits)
    {
        if (candidate == nullptr || candidate == &self)     continue;
        if (!candidate->isAlive())                          continue;
        if (candidate->getTeam() != selfTeam)               continue;
        if (candidate->getUnitType() != UnitType::Minion)   continue;

        const float distSq = selfCenter.distanceSquaredTo(candidate->getCenter());
        if (distSq < bestDistSq)
        {
            bestDistSq = distSq;
            best = candidate;
        }
    }

    return best;
}

float ChampionAIController::distanceToNearestAllyMinion(
    const Champion& self,
    const std::vector<Unit*>& activeUnits) const
{
    const Unit* ally = findNearestAllyMinion(self, activeUnits);
    if (ally == nullptr)
    {
        return std::numeric_limits<float>::max();
    }
    return self.getCenter().distanceTo(ally->getCenter());
}

bool ChampionAIController::takeWantsToCastQ()
{
    const bool wanted = m_wantsToCastQ;
    m_wantsToCastQ = false; // consume: next frame must re-set it
    return wanted;
}

Unit* ChampionAIController::getIntendedQTarget() const
{
    return m_intendedQTarget;
}
