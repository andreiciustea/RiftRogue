#include "core/Game.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

#include "data/GameConstants.h"
#include "systems/CollisionSystem.h"

Game::Game()
    : m_window(nullptr),
      m_renderer(nullptr),
      m_windowWidth(1280),
      m_windowHeight(720),
      m_initialized(false),
      m_gameState(GameState::Running),
      m_matchTimeSeconds(0.0f),
      m_map(1280.0f, 720.0f),
      m_waveManager(),
      m_combatSystem(),
      m_minions(),
      m_projectiles(),
      m_playerChampion(),
      m_keyW(false),
      m_keyA(false),
      m_keyS(false),
      m_keyD(false),
      m_enemyChampion(),
      m_enemyAI(),
      m_towers(),
      m_blueBase(),
      m_redBase(),
      m_hud(),
      m_shop()
{
}

Game::~Game()
{
    shutdown();
}

bool Game::initialize(const std::string& title, int width, int height)
{
    m_windowWidth = width;
    m_windowHeight = height;

    m_map = Map(static_cast<float>(width), static_cast<float>(height));

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
        return false;
    }

    m_window = SDL_CreateWindow(
        title.c_str(),
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        m_windowWidth,
        m_windowHeight,
        SDL_WINDOW_SHOWN
    );

    if (m_window == nullptr)
    {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return false;
    }

    m_renderer = SDL_CreateRenderer(
        m_window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (m_renderer == nullptr)
    {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
        SDL_Quit();
        return false;
    }

    // Enable alpha blending so the target-line visualization can be
    // rendered semi-transparently without obscuring units behind it.
    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);

    m_initialized = true;
    resetMatch();

    std::cout << "RiftRogue initialized successfully.\n";
    return true;
}

void Game::run()
{
    if (!m_initialized)
    {
        std::cerr << "Game cannot run because it was not initialized.\n";
        return;
    }

    Uint32 previousTicks = SDL_GetTicks();

    while (isRunning())
    {
        const Uint32 currentTicks = SDL_GetTicks();
        float deltaTime = static_cast<float>(currentTicks - previousTicks) / 1000.0f;
        previousTicks = currentTicks;

        // Clamp to avoid huge time steps after window drag / debug pause.
        if (deltaTime > GameConstants::kMaxDeltaTime)
        {
            deltaTime = GameConstants::kMaxDeltaTime;
        }

        processInput();
        update(deltaTime);
        render();
    }
}

void Game::shutdown()
{
    m_minions.clear();
    m_projectiles.clear();
    m_towers.clear();

    if (m_renderer != nullptr)
    {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }

    if (m_window != nullptr)
    {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }

    if (m_initialized)
    {
        SDL_Quit();
        m_initialized = false;
    }
}

void Game::resetMatch()
{
    m_gameState = GameState::Running;
    m_matchTimeSeconds = 0.0f;
    m_minions.clear();
    m_projectiles.clear();
    m_towers.clear();
    m_waveManager.reset();
    m_combatSystem.clearAllTargets();

    // Respawn the player champion on the blue side.
    Stats playerStats;
    playerStats.maxHealth     = GameConstants::kPlayerChampionMaxHealth;
    playerStats.currentHealth = GameConstants::kPlayerChampionMaxHealth;
    playerStats.maxMana       = GameConstants::kPlayerChampionMaxMana;
    playerStats.currentMana   = GameConstants::kPlayerChampionMaxMana;
    playerStats.attackDamage  = GameConstants::kPlayerChampionAttackDamage;
    playerStats.attackRange   = GameConstants::kPlayerChampionAttackRange;
    playerStats.attackCooldown = GameConstants::kPlayerChampionAttackCooldown;
    playerStats.moveSpeed     = GameConstants::kPlayerChampionMoveSpeed;
    playerStats.armor         = GameConstants::kPlayerChampionArmor;

    const Vector2 spawn = m_map.getLane().getBlueChampionSpawn();
    m_playerChampion = Champion(spawn, Team::Blue, playerStats, /*isPlayerControlled=*/true);
    m_playerChampion.setWorldBounds(static_cast<float>(m_windowWidth),
                                     static_cast<float>(m_windowHeight));
    {
        const SDL_FRect lb = m_map.getLane().getBounds();
        const float padX = 120.0f;
        const float padY = 40.0f;
        m_playerChampion.setLaneBounds(lb.x - padX,
                                       lb.y - padY,
                                       lb.w + padX * 2.0f,
                                       lb.h + padY * 2.0f);
    }
    m_playerChampion.setUsesProjectileAttack(true);

    // (Re)spawn the enemy AI champion on the red side near its base.
    // Same shape as the player spawn, just using red-team constants and
    // the red champion spawn point.
    Stats enemyStats;
    enemyStats.maxHealth      = GameConstants::kEnemyChampionMaxHealth;
    enemyStats.currentHealth  = GameConstants::kEnemyChampionMaxHealth;
    enemyStats.maxMana        = GameConstants::kEnemyChampionMaxMana;
    enemyStats.currentMana    = GameConstants::kEnemyChampionMaxMana;
    enemyStats.attackDamage   = GameConstants::kEnemyChampionAttackDamage;
    enemyStats.attackRange    = GameConstants::kEnemyChampionAttackRange;
    enemyStats.attackCooldown = GameConstants::kEnemyChampionAttackCooldown;
    enemyStats.moveSpeed      = GameConstants::kEnemyChampionMoveSpeed;
    enemyStats.armor          = GameConstants::kEnemyChampionArmor;

    const Vector2 enemySpawn = m_map.getLane().getRedChampionSpawn();
    m_enemyChampion = Champion(enemySpawn, Team::Red, enemyStats, /*isPlayerControlled=*/false);
    m_enemyChampion.setWorldBounds(static_cast<float>(m_windowWidth),
                                    static_cast<float>(m_windowHeight));
    {
        const SDL_FRect lb = m_map.getLane().getBounds();
        const float padX = 120.0f;
        const float padY = 40.0f;
        m_enemyChampion.setLaneBounds(lb.x - padX,
                                      lb.y - padY,
                                      lb.w + padX * 2.0f,
                                      lb.h + padY * 2.0f);
    }
    m_enemyChampion.setUsesProjectileAttack(true);

    // Clear held movement keys and AI state so nothing leaks across reset.
    m_keyW = m_keyA = m_keyS = m_keyD = false;
    m_enemyAI.reset();

    // Spawn the four lane towers. They exist for the full match and are
    // only removed from m_towers when destroyed.
    spawnLaneTowers();

    // Bases. They live for the whole match and become attackable only
    // once all of their team's towers are down (checked each frame).
    Stats baseStats;
    baseStats.maxHealth      = GameConstants::kBaseMaxHealth;
    baseStats.currentHealth  = GameConstants::kBaseMaxHealth;
    baseStats.armor          = GameConstants::kBaseArmor;
    baseStats.moveSpeed      = 0.0f;
    baseStats.attackDamage   = 0.0f; // bases don't attack
    baseStats.attackRange    = 0.0f;
    baseStats.attackCooldown = 0.0f;

    const Lane& lane = m_map.getLane();
    m_blueBase = BaseCore(lane.getBlueBasePosition(), Team::Blue, baseStats);
    m_redBase  = BaseCore(lane.getRedBasePosition(),  Team::Red,  baseStats);
    m_blueBase.setAttackable(false);
    m_redBase.setAttackable(false);

    m_shop.reset();
}

void Game::processInput()
{
    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_QUIT)
        {
            m_gameState = GameState::Quitting;
            continue;
        }

        // WASD pressed-state is tracked across frames so diagonal
        // movement works when two keys are held at once.
        if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP)
        {
            const bool down = (event.type == SDL_KEYDOWN);
            const int sym = event.key.keysym.sym;

            // Single-press actions only fire on key-down.
            if (down)
            {
                switch (sym)
                {
                case SDLK_ESCAPE:
                    m_gameState = GameState::Quitting;
                    break;

                case SDLK_p:
                    if (m_gameState == GameState::Running)
                    {
                        m_gameState = GameState::Paused;
                    }
                    else if (m_gameState == GameState::Paused)
                    {
                        m_gameState = GameState::Running;
                    }
                    break;

                case SDLK_r:
                    resetMatch();
                    break;

                // Shop toggle (B). Only meaningful while the match is
                // active; ignored in Paused/Victory/Defeat to avoid
                // weird UI states.
                case SDLK_b:
                    if (m_gameState == GameState::Running)
                    {
                        m_shop.toggle();
                    }
                    break;

                // Shop purchase slots (1-4). Silently ignored when shop
                // is closed, or when the champion is dead - Shop::
                // tryBuyItem handles both.
                case SDLK_1: m_shop.tryBuyItem(m_playerChampion, 0); break;
                case SDLK_2: m_shop.tryBuyItem(m_playerChampion, 1); break;
                case SDLK_3: m_shop.tryBuyItem(m_playerChampion, 2); break;
                case SDLK_4: m_shop.tryBuyItem(m_playerChampion, 3); break;

                // Ability cast keys. Only meaningful while the match is
                // running disabled during pause / match-end.
                case SDLK_q:
                    if (m_gameState == GameState::Running)
                    {
                        tryCastPlayerAbilityQ();
                    }
                    break;
                case SDLK_e:
                    if (m_gameState == GameState::Running)
                    {
                        tryCastPlayerAbilityE();
                    }
                    break;

                default:
                    break;
                }
            }

            // Movement keys: react to both press and release.
            switch (sym)
            {
            case SDLK_w: m_keyW = down; break;
            case SDLK_a: m_keyA = down; break;
            case SDLK_s: m_keyS = down; break;
            case SDLK_d: m_keyD = down; break;
            default: break;
            }
        }
    }
}

void Game::update(float deltaTime)
{
    // Match is paused OR over: don't advance gameplay. We still render
    // normally so the player keeps seeing the world (frozen) plus any
    // match-end overlay, and the R key still resets.
    if (m_gameState == GameState::Paused ||
        m_gameState == GameState::Victory ||
        m_gameState == GameState::Defeat)
    {
        return;
    }

    m_matchTimeSeconds += deltaTime;

    // Spawn new waves based on match time.
    m_waveManager.update(m_matchTimeSeconds, m_map.getLane(), m_minions);

    // Refresh base gating BEFORE building activeUnits. Targeting
    // functions read base.isAttackable() to decide whether the base is a
    // valid candidate this frame, so it must be current.
    updateBaseAttackability();

    // Active-unit view, reused by AI and targeting. Includes both
    // champions so minions naturally consider them as valid targets.
    const std::vector<Unit*> activeUnits = collectActiveUnits();

    // Decide.
    updatePlayerChampion(deltaTime, activeUnits);
    updateEnemyChampion(deltaTime, activeUnits);
    updateMinionAI(activeUnits);
    updateTowers(activeUnits);

    // Move minions (champions moved inside their own update methods,
    // towers never move).
    for (auto& minion : m_minions)
    {
        if (minion)
        {
            minion->update(deltaTime);
        }
    }

    // Towers tick their cooldown via update() even though they don't move.
    for (auto& tower : m_towers)
    {
        if (tower)
        {
            tower->update(deltaTime);
        }
    }

    // Separate overlapping minions.
    applyMinionSeparation();

    // Combat resolution.
    resolveMinionCombat();
    resolvePlayerChampionCombat();
    resolveEnemyChampionCombat();
    resolveTowerCombat();

    // Projectiles.
    updateProjectiles(deltaTime);
    resolveProjectileHits();

    // Clean-up.
    cullDeadMinions();
    cullInactiveProjectiles();
    cullDestroyedTowers();

    // Champion kill bounties checked after cull so the last-damager
    // pointer is still valid if the victim died this frame.
    checkChampionKillBounty(m_playerChampion);
    checkChampionKillBounty(m_enemyChampion);

    // Match-end check comes last so it can react to any base that was
    // destroyed this frame.
    checkMatchEnd();
}

std::vector<Unit*> Game::collectActiveUnits() const
{
    std::vector<Unit*> units;
    units.reserve(m_minions.size() + m_towers.size() + 4);

    for (const auto& minion : m_minions)
    {
        if (minion && minion->isAlive())
        {
            units.push_back(minion.get());
        }
    }

    for (const auto& tower : m_towers)
    {
        if (tower && tower->isAlive())
        {
            units.push_back(tower.get());
        }
    }

    // Include both champions so targeting systems see them. const_cast
    // here because the method is const (it doesn't mutate ownership),
    // but activeUnits must expose mutable Unit* for the combat system.
    if (m_playerChampion.isAlive())
    {
        units.push_back(const_cast<Champion*>(&m_playerChampion));
    }
    if (m_enemyChampion.isAlive())
    {
        units.push_back(const_cast<Champion*>(&m_enemyChampion));
    }

    // Bases are included ONLY when attackable. When towers are still
    // shielding them, they're simply absent from the world's target list
    // cleaner than forcing every targeting function to special-case
    // BaseCore with an extra attackability check.
    if (m_blueBase.isAlive() && m_blueBase.isAttackable())
    {
        units.push_back(const_cast<BaseCore*>(&m_blueBase));
    }
    if (m_redBase.isAlive() && m_redBase.isAttackable())
    {
        units.push_back(const_cast<BaseCore*>(&m_redBase));
    }

    return units;
}

void Game::resolveMinionCombat()
{
    // Two-pass: collect intended attacks, then apply them. Keeps the loop
    // deterministic even if units die mid-resolution.
    struct PendingAttack
    {
        Minion* attacker;
        Unit* target;
        bool ranged;
    };

    std::vector<PendingAttack> pending;
    pending.reserve(m_minions.size());

    for (auto& minionPtr : m_minions)
    {
        if (!minionPtr || !minionPtr->isAlive())
        {
            continue;
        }

        Minion& minion = *minionPtr;
        Unit* target = minion.getCurrentTarget();

        if (target == nullptr || !minion.canKeepTarget(target) || !minion.canAttack())
        {
            continue;
        }

        pending.push_back({ &minion, target, minion.usesProjectileAttack() });
    }

    for (const PendingAttack& attack : pending)
    {
        Minion* attacker = attack.attacker;
        Unit* target = attack.target;

        if (attacker == nullptr || target == nullptr) continue;
        if (!attacker->isAlive() || !target->isAlive()) continue;
        if (!attacker->canKeepTarget(target) || !attacker->canAttack()) continue;

        if (attack.ranged)
        {
            spawnProjectileFromMinion(*attacker, *target);
        }
        else
        {
            target->takeDamage(attacker->getStats().attackDamage, attacker);
        }

        attacker->resetAttackTimer();
        attacker->setBehaviorState(MinionState::Attacking);
    }
}

void Game::cullDeadMinions()
{
    // Award gold for each dying minion. tryAwardKillBounty pays out
    // only when the last damager is a champion, so tower kills don't
    // grant gold.
    for (auto& minionPtr : m_minions)
    {
        if (!minionPtr) continue;
        if (minionPtr->isAlive()) continue;

        tryAwardKillBounty(*minionPtr, minionPtr->getGoldValue());
    }

    auto newEnd = std::remove_if(
        m_minions.begin(),
        m_minions.end(),
        [](const std::unique_ptr<Minion>& minion)
        {
            return !minion || !minion->isAlive();
        });

    m_minions.erase(newEnd, m_minions.end());
}

void Game::cullInactiveProjectiles()
{
    const float leftBound  = -GameConstants::kProjectileCullMargin;
    const float rightBound = static_cast<float>(m_windowWidth)
                           + GameConstants::kProjectileCullMargin;

    auto newEnd = std::remove_if(
        m_projectiles.begin(),
        m_projectiles.end(),
        [leftBound, rightBound](const Projectile& projectile)
        {
            if (!projectile.isActive())
            {
                return true;
            }

            const float x = projectile.getPosition().x;
            return (x < leftBound || x > rightBound);
        });

    m_projectiles.erase(newEnd, m_projectiles.end());
}

void Game::render()
{
    m_map.render(m_renderer);

    renderStructures();
    renderBases();
    renderTowers();

    for (const auto& minion : m_minions)
    {
        if (minion)
        {
            minion->render(m_renderer);
        }
    }

    renderPlayerChampion();
    renderEnemyChampion();

    renderTargetLines();

    for (const auto& projectile : m_projectiles)
    {
        projectile.render(m_renderer);
    }

    // Drawn last so it covers everything: semi-transparent green on
    // victory, semi-transparent red on defeat, nothing otherwise.
    renderMatchEndOverlay();

    // HUD is the last thing drawn, so it always sits on top of the
    // world and any match-end overlay. Victory/defeat banner text from
    // HUD is drawn on top of the color overlay band for readability.
    m_hud.render(m_renderer, *this);

    // Shop is drawn after the HUD so its panel sits on top of every
    // other element when open. render() is a no-op when the shop is
    // closed.
    m_shop.render(m_renderer, m_playerChampion, m_windowWidth, m_windowHeight);

    SDL_RenderPresent(m_renderer);
}

void Game::renderStructures() const
{
    // Stub kept as a hook for future non-entity background lane elements
    // (altar markers, camps, etc.). Towers and bases render separately.
    (void)m_renderer;
}

void Game::renderBases() const
{
    m_blueBase.render(m_renderer);
    m_redBase.render(m_renderer);
}

void Game::renderTowers() const
{
    for (const auto& tower : m_towers)
    {
        if (tower)
        {
            tower->render(m_renderer);
        }
    }
}

void Game::renderTargetLines() const
{
    // Thin semi-transparent line from each attacking minion to its target.
    // Huge readability boost at zero gameplay cost; makes it obvious which
    // minion is shooting at which during a skirmish.
    for (const auto& minionPtr : m_minions)
    {
        if (!minionPtr || !minionPtr->isAlive())
        {
            continue;
        }

        const Minion& minion = *minionPtr;
        const Unit* target = minion.getCurrentTarget();
        if (target == nullptr || !target->isAlive())
        {
            continue;
        }

        if (minion.getBehaviorState() != MinionState::Attacking &&
            minion.getBehaviorState() != MinionState::Holding)
        {
            continue;
        }

        const Vector2 a = minion.getCenter();
        const Vector2 b = target->getCenter();

        if (minion.getTeam() == Team::Blue)
        {
            SDL_SetRenderDrawColor(m_renderer, 120, 200, 255, GameConstants::kTargetLineAlpha);
        }
        else if (minion.getTeam() == Team::Red)
        {
            SDL_SetRenderDrawColor(m_renderer, 255, 160, 160, GameConstants::kTargetLineAlpha);
        }
        else
        {
            SDL_SetRenderDrawColor(m_renderer, 200, 200, 200, GameConstants::kTargetLineAlpha);
        }

        SDL_RenderDrawLineF(m_renderer, a.x, a.y, b.x, b.y);
    }
}

bool Game::isRunning() const
{
    return m_gameState != GameState::Quitting;
}

void Game::updateMinionAI(const std::vector<Unit*>& activeUnits)
{
    const Lane& lane = m_map.getLane();
    const float laneCenterY = lane.getCenterY();

    for (auto& minionPtr : m_minions)
    {
        if (!minionPtr || !minionPtr->isAlive())
        {
            continue;
        }

        Minion& minion = *minionPtr;

        // Re-target if the current target is no longer valid.
        Unit* current = minion.getCurrentTarget();
        if (!minion.canKeepTarget(current))
        {
            current = choosePreferredTarget(minion, activeUnits);
            minion.setCurrentTarget(current);
        }

        Vector2 desired = minion.getPosition();

        if (current != nullptr)
        {
            minion.setAdvancing(false);
            const float xSign = (minion.getTeam() == Team::Blue) ? -1.0f : 1.0f;

            if (minion.isMelee())
            {
                desired.x = current->getPosition().x
                          + (GameConstants::kMeleeAttackOffsetX * xSign);
                desired.y = current->getPosition().y
                          + (minion.getFormationOffset()
                             * GameConstants::kMeleeAttackOffsetYScale);
            }
            else if (minion.isCaster())
            {
                const Minion* anchor = findNearestFrontlineAnchor(minion);
                if (anchor != nullptr)
                {
                    desired.x = anchor->getPosition().x
                              - (GameConstants::kCasterAnchorOffsetX * xSign);
                    // Use continuous scaling of the formation offset instead
                    // of a ternary that collapsed 3 casters onto 2 y-lines.
                    desired.y = anchor->getPosition().y
                              + (minion.getFormationOffset() * 0.7f);
                }
                else
                {
                    desired.x = current->getPosition().x
                              + (GameConstants::kCasterFallbackOffsetX * xSign);
                    desired.y = current->getPosition().y
                              + minion.getFormationOffset();
                }
            }
            else
            {
                const Minion* anchor = findNearestFrontlineAnchor(minion);
                if (anchor != nullptr)
                {
                    desired.x = anchor->getPosition().x
                              - (GameConstants::kSiegeAnchorOffsetX * xSign);
                }
                else
                {
                    desired.x = current->getPosition().x
                              + (GameConstants::kSiegeFallbackOffsetX * xSign);
                }
                desired.y = laneCenterY - (minion.getHeight() * 0.5f);
            }

            desired.y = clampLaneY(desired.y);
            minion.setDesiredPosition(desired);
            minion.setBehaviorState(MinionState::Holding);
        }
        else
        {
            // No target: advance down the lane in formation.
            if (minion.isMelee())
            {
                minion.setAdvancing(true);
                desired.x = minion.getPosition().x;
                desired.y = laneCenterY - (minion.getHeight() * 0.5f)
                          + minion.getFormationOffset();
            }
            else if (minion.isCaster())
            {
                const Minion* anchor = findNearestFrontlineAnchor(minion);
                if (anchor != nullptr)
                {
                    minion.setAdvancing(false);
                    const float xSign = (minion.getTeam() == Team::Blue) ? -1.0f : 1.0f;
                    desired.x = anchor->getPosition().x
                              - (GameConstants::kCasterFormingOffsetX * xSign);
                    desired.y = anchor->getPosition().y
                              + (minion.getFormationOffset() * 0.7f);
                    minion.setBehaviorState(MinionState::Forming);
                }
                else
                {
                    minion.setAdvancing(true);
                    desired.x = minion.getPosition().x;
                    desired.y = laneCenterY - (minion.getHeight() * 0.5f)
                              + minion.getFormationOffset();
                    minion.setBehaviorState(MinionState::Advancing);
                }
            }
            else
            {
                const Minion* anchor = findNearestFrontlineAnchor(minion);
                if (anchor != nullptr)
                {
                    minion.setAdvancing(false);
                    const float xSign = (minion.getTeam() == Team::Blue) ? -1.0f : 1.0f;
                    desired.x = anchor->getPosition().x
                              - (GameConstants::kSiegeAnchorOffsetX * xSign);
                    desired.y = laneCenterY - (minion.getHeight() * 0.5f);
                    minion.setBehaviorState(MinionState::Forming);
                }
                else
                {
                    minion.setAdvancing(true);
                    desired.x = minion.getPosition().x;
                    desired.y = laneCenterY - (minion.getHeight() * 0.5f);
                    minion.setBehaviorState(MinionState::Advancing);
                }
            }

            desired.y = clampLaneY(desired.y);
            minion.setDesiredPosition(desired);
        }
    }
}

void Game::applyMinionSeparation()
{
    for (std::size_t i = 0; i < m_minions.size(); ++i)
    {
        if (!m_minions[i] || !m_minions[i]->isAlive())
        {
            continue;
        }

        for (std::size_t j = i + 1; j < m_minions.size(); ++j)
        {
            if (!m_minions[j] || !m_minions[j]->isAlive())
            {
                continue;
            }

            Minion& a = *m_minions[i];
            Minion& b = *m_minions[j];

            const float dx = b.getCenter().x - a.getCenter().x;
            const float dy = b.getCenter().y - a.getCenter().y;
            const float absDx = std::fabs(dx);
            const float absDy = std::fabs(dy);

            if (a.getTeam() == b.getTeam())
            {
                // Allies: only resolve overlap between minions of the same
                // wave. Different-wave allies intentionally clip so new
                // waves don't catch on old ones.
                if (!a.isSameWaveAs(b))
                {
                    continue;
                }

                if (absDx < GameConstants::kAllySameWaveMinDx
                 && absDy < GameConstants::kAllySameWaveMinDy)
                {
                    Vector2 posA = a.getPosition();
                    Vector2 posB = b.getPosition();
                    const float directionY = (dy >= 0.0f) ? 1.0f : -1.0f;
                    posA.y -= GameConstants::kAllyYAdjustment * directionY;
                    posB.y += GameConstants::kAllyYAdjustment * directionY;
                    a.setPosition(posA);
                    b.setPosition(posB);
                }

                // Enforce role layering: melee in front of casters
                auto roleRank = [](const Minion& m) -> int
                {
                    if (m.isMelee()) return 0;
                    if (m.isCaster()) return 1;
                    return 2;
                };

                const int rankA = roleRank(a);
                const int rankB = roleRank(b);

                if (rankA != rankB)
                {
                    Minion* front = (rankA < rankB) ? &a : &b;
                    Minion* back  = (rankA < rankB) ? &b : &a;

                    if (front->getTeam() == Team::Blue)
                    {
                        const float maxBackX = front->getPosition().x
                                             - GameConstants::kRoleSpacingX;
                        if (back->getPosition().x > maxBackX)
                        {
                            Vector2 pos = back->getPosition();
                            pos.x = maxBackX;
                            back->setPosition(pos);
                        }
                    }
                    else
                    {
                        const float minBackX = front->getPosition().x
                                             + GameConstants::kRoleSpacingX;
                        if (back->getPosition().x < minBackX)
                        {
                            Vector2 pos = back->getPosition();
                            pos.x = minBackX;
                            back->setPosition(pos);
                        }
                    }
                }
            }
            else
            {
                // Enemies: push apart if overlapping.
                if (absDx < GameConstants::kEnemyOverlapDx
                 && absDy < GameConstants::kEnemyOverlapDy)
                {
                    const float overlap = GameConstants::kEnemyOverlapDx - absDx;
                    const float push = overlap * 0.5f;
                    const float directionX = (dx >= 0.0f) ? 1.0f : -1.0f;

                    Vector2 posA = a.getPosition();
                    Vector2 posB = b.getPosition();
                    posA.x -= push * directionX;
                    posB.x += push * directionX;
                    a.setPosition(posA);
                    b.setPosition(posB);
                }
            }
        }
    }
}

void Game::updateProjectiles(float deltaTime)
{
    for (auto& projectile : m_projectiles)
    {
        projectile.update(deltaTime);
    }
}

void Game::spawnProjectileFromMinion(Minion& attacker, Unit& target)
{
    const Vector2 start = attacker.getCenter();
    const Vector2 targetCenter = target.getCenter();
    const Vector2 direction = (targetCenter - start).normalized();

    const bool heavy = attacker.isSiege();
    const float speed = heavy
        ? GameConstants::kProjectileSpeedSiege
        : GameConstants::kProjectileSpeedRanged;
    const float radius = heavy
        ? GameConstants::kProjectileRadiusSiege
        : GameConstants::kProjectileRadiusRanged;

    m_projectiles.emplace_back(
        start,
        direction * speed,
        attacker.getTeam(),
        attacker.getStats().attackDamage,
        radius,
        heavy,
        &attacker
    );
}

void Game::resolveProjectileHits()
{
    // Projectiles check all possible targets: minions, both champions,
    // and towers. Team-based filtering handles friendly fire.
    for (auto& projectile : m_projectiles)
    {
        if (!projectile.isActive())
        {
            continue;
        }

        const Team projectileTeam = projectile.getTeam();
        const SDL_FRect pBounds = projectile.getBounds();
        Unit* const projectileAttacker = projectile.getAttacker();

        auto tryHit = [&](Unit* target) -> bool
        {
            if (target == nullptr || !target->isAlive()) return false;
            if (target->getTeam() == projectileTeam)     return false;
            if (target->getTeam() == Team::Neutral)      return false;

            if (CollisionSystem::intersects(pBounds, target->getBounds()))
            {
                // Credit the projectile's original attacker (not the
                // projectile itself) so kill attribution for gold works.
                target->takeDamage(projectile.getDamage(), projectileAttacker);
                projectile.deactivate();
                return true;
            }
            return false;
        };

        // Minions first (most common target).
        bool hit = false;
        for (auto& minion : m_minions)
        {
            if (minion && tryHit(minion.get())) { hit = true; break; }
        }
        if (hit) continue;

        // Champions next. The alive check inside tryHit guards against
        // shooting a respawning champion.
        if (tryHit(&m_playerChampion)) continue;
        if (tryHit(&m_enemyChampion))  continue;

        // Towers last.
        for (auto& tower : m_towers)
        {
            if (tower && tryHit(tower.get())) { hit = true; break; }
        }
        if (hit) continue;

        // Bases - only when attackable. Projectiles could be mid-flight
        // toward a base that's since been re-shielded, so double-check.
        if (m_blueBase.isAttackable() && tryHit(&m_blueBase)) continue;
        if (m_redBase.isAttackable()  && tryHit(&m_redBase))  continue;
    }
}

Unit* Game::choosePreferredTarget(Unit& attacker, const std::vector<Unit*>& activeUnits) const
{
    // Shared by minions and the player champion. The attacker type only
    // matters for role-preference scoring: minions give bonuses for
    // attacking squishier back-line enemies first. Champions use plain
    // distance-based scoring.
    Unit* bestTarget = nullptr;
    float bestScore = std::numeric_limits<float>::max();

    const Vector2 attackerCenter = attacker.getCenter();
    const float acquireRange = attacker.getStats().attackRange
                             + GameConstants::kTargetAcquireRangeBonus;

    const Minion* attackerAsMinion = (attacker.getUnitType() == UnitType::Minion)
        ? static_cast<const Minion*>(&attacker)
        : nullptr;

    for (Unit* candidate : activeUnits)
    {
        if (candidate == nullptr || candidate == &attacker || !candidate->isAlive())
        {
            continue;
        }

        if (candidate->getTeam() == attacker.getTeam()
         || candidate->getTeam() == Team::Neutral)
        {
            continue;
        }

        const Vector2 candidateCenter = candidate->getCenter();
        if (attackerCenter.distanceTo(candidateCenter) > acquireRange)
        {
            continue;
        }

        // Base score = weighted distance.
        const float dx = std::fabs(candidateCenter.x - attackerCenter.x);
        const float dy = std::fabs(candidateCenter.y - attackerCenter.y);
        float score = (dx * GameConstants::kTargetScoreDxWeight)
                    + (dy * GameConstants::kTargetScoreDyWeight);

        // Minion-vs-minion: add role-preference bonuses so melee prefer
        // casters and vice versa. Skipped when the attacker is a
        // champion or when the candidate isn't a minion.
        if (attackerAsMinion != nullptr && candidate->getUnitType() == UnitType::Minion)
        {
            const Minion* enemy = static_cast<const Minion*>(candidate);
            if (attackerAsMinion->isMelee())
            {
                if (enemy->isCaster())     score += GameConstants::kMeleePrefersCasterScore;
                else if (enemy->isSiege()) score += GameConstants::kMeleePrefersSiegeScore;
            }
            else
            {
                if (enemy->isCaster())     score += GameConstants::kCasterPrefersCasterScore;
                else if (enemy->isSiege()) score += GameConstants::kCasterPrefersSiegeScore;
            }
        }

        if (score < bestScore)
        {
            bestScore = score;
            bestTarget = candidate;
        }
    }

    return bestTarget;
}

const Minion* Game::findNearestFrontlineAnchor(const Minion& minion) const
{
    // Melee units are their own anchor.
    if (minion.isMelee())
    {
        return &minion;
    }

    const Minion* best = nullptr;
    float bestDistance = std::numeric_limits<float>::max();

    for (const auto& otherPtr : m_minions)
    {
        if (!otherPtr || !otherPtr->isAlive())
        {
            continue;
        }

        const Minion& other = *otherPtr;

        if (&other == &minion)            continue;
        if (other.getTeam() != minion.getTeam()) continue;
        if (!other.isSameWaveAs(minion))  continue;
        if (!other.isMelee())             continue;

        const float dx = other.getPosition().x - minion.getPosition().x;

        // An anchor is only useful if it's ahead of this minion in the
        // team's advance direction (blue advances right, red left).
        const bool aheadForBlue = (minion.getTeam() == Team::Blue && dx > 0.0f);
        const bool aheadForRed  = (minion.getTeam() == Team::Red  && dx < 0.0f);
        if (!aheadForBlue && !aheadForRed)
        {
            continue;
        }

        const float distance = std::fabs(dx);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            best = &other;
        }
    }

    return best;
}

float Game::clampLaneY(float y) const
{
    const Lane& lane = m_map.getLane();
    const float laneTop = lane.getBounds().y + GameConstants::kLaneTopPadding;
    const float laneBottom = lane.getBounds().y
                           + lane.getBounds().h
                           - GameConstants::kLaneBottomPadding;

    if (y < laneTop)    return laneTop;
    if (y > laneBottom) return laneBottom;
    return y;
}



void Game::updatePlayerChampion(float deltaTime,
                                const std::vector<Unit*>& activeUnits)
{
    // Dead + not respawning -> nothing to do. Dead + respawning is still
    // updated so the respawn timer advances.
    if (!m_playerChampion.isAlive() && !m_playerChampion.isRespawning())
    {
        return;
    }

    // 1. Input -> movement direction
    // Only set move direction if alive; respawning champions shouldn't
    // move. When revived, Champion::respawnNow() resets the direction.
    if (m_playerChampion.isAlive())
    {
        updatePlayerMoveDirectionFromKeyboard();
    }

    // 2. Advance the champion (movement, cooldown, respawn tick)
    // Champion::update handles the respawn-vs-alive branching internally
    // and applies its own world-bounds clamp.
    m_playerChampion.update(deltaTime);

    // 3. Target acquisition / retention
    if (m_playerChampion.isAlive())
    {
        Unit* current = m_playerChampion.getCurrentTarget();
        if (!m_playerChampion.canKeepTarget(current))
        {
            current = choosePreferredTarget(m_playerChampion, activeUnits);
            m_playerChampion.setCurrentTarget(current);
        }
    }
    else
    {
        // Respawning / dead: drop any stale target pointer.
        m_playerChampion.clearCurrentTarget();
    }
}

void Game::updatePlayerMoveDirectionFromKeyboard()
{
    // WASD -> 8-directional movement vector.
    float dx = 0.0f;
    float dy = 0.0f;
    if (m_keyW) dy -= 1.0f;
    if (m_keyS) dy += 1.0f;
    if (m_keyA) dx -= 1.0f;
    if (m_keyD) dx += 1.0f;

    if (dx == 0.0f && dy == 0.0f)
    {
        m_playerChampion.stopMovement();
    }
    else
    {
        // Champion::setMoveDirection normalizes internally, so diagonal
        // movement isn't faster than cardinal movement.
        m_playerChampion.setMoveDirection(Vector2(dx, dy));
    }
}

void Game::resolvePlayerChampionCombat()
{
    if (!m_playerChampion.isAlive())
    {
        return;
    }

    Unit* target = m_playerChampion.getCurrentTarget();
    if (target == nullptr)                             return;
    if (!m_playerChampion.canKeepTarget(target))       return;
    if (!m_playerChampion.canAttack())                 return;

    if (m_playerChampion.usesProjectileAttack())
    {
        spawnProjectileFromChampion(m_playerChampion, *target,
                                    GameConstants::kPlayerProjectileSpeed,
                                    GameConstants::kPlayerProjectileRadius);
    }
    else
    {
        target->takeDamage(m_playerChampion.getStats().attackDamage,
                           &m_playerChampion);
    }

    m_playerChampion.resetAttackTimer();
}

void Game::spawnProjectileFromChampion(Champion& attacker, Unit& target,
                                       float speed, float radius)
{
    const Vector2 start = attacker.getCenter();
    const Vector2 targetCenter = target.getCenter();
    const Vector2 direction = (targetCenter - start).normalized();

    // Champion projectiles fly faster than minion ones so auto-attacks
    // feel punchier. Both player and AI champion use this same helper.
    m_projectiles.emplace_back(
        start,
        direction * speed,
        attacker.getTeam(),
        attacker.getStats().attackDamage,
        radius,
        /*heavyShot=*/false,
        &attacker
    );
}

void Game::renderPlayerChampion() const
{
    // Delegated to Champion::render, but factored into its own phase so
    // target-line + structure rendering can be layered around it in a
    // predictable order.
    m_playerChampion.render(m_renderer);

    // Draw an attack-range ring in the team color when a target is held,
    // so the player can see when they're actually in range without
    // trial-and-error clicking. One draw call, trivial overhead.
    if (!m_playerChampion.isAlive()) return;

    const Unit* target = m_playerChampion.getCurrentTarget();
    if (target == nullptr) return;

    const Vector2 a = m_playerChampion.getCenter();
    const Vector2 b = target->getCenter();

    SDL_SetRenderDrawColor(m_renderer, 220, 220, 255,
                           GameConstants::kTargetLineAlpha);
    SDL_RenderDrawLineF(m_renderer, a.x, a.y, b.x, b.y);
}



void Game::updateEnemyChampion(float deltaTime,
                               const std::vector<Unit*>& activeUnits)
{
    // Dead + not respawning -> nothing to do. Dead + respawning still
    // advances the respawn timer via Champion::update below.
    if (!m_enemyChampion.isAlive() && !m_enemyChampion.isRespawning())
    {
        return;
    }

    // The AI controller reads the world and writes move-direction + target
    // onto the champion. It never applies damage or spawns projectiles
    // itself that happens in resolveEnemyChampionCombat() below, in
    // the same pattern as the player champion.
    if (m_enemyChampion.isAlive())
    {
        m_enemyAI.update(deltaTime,
                         m_enemyChampion,
                         &m_playerChampion,
                         activeUnits,
                         m_map.getLane());

        // The AI may have decided to cast Q this frame. The controller
        // can't spawn projectiles itself (it doesn't own m_projectiles),
        // so Game reads the intent here and performs the actual spawn.
        // takeWantsToCastQ() consumes the flag so it doesn't re-fire.
        if (m_enemyAI.takeWantsToCastQ())
        {
            Unit* target = m_enemyAI.getIntendedQTarget();
            if (target != nullptr && target->isAlive())
            {
                if (m_enemyChampion.tryCastQ())
                {
                    spawnAbilityQProjectile(m_enemyChampion, *target);
                }
            }
        }
    }

    // Champion::update handles movement, cooldown, respawn timer, and
    // world-bounds clamping identical to the player's flow.
    m_enemyChampion.update(deltaTime);

    // If the AI picked a target but that target has since died or left
    // range, drop it so combat resolution doesn't see a stale pointer.
    if (m_enemyChampion.isAlive())
    {
        Unit* current = m_enemyChampion.getCurrentTarget();
        if (!m_enemyChampion.canKeepTarget(current))
        {
            m_enemyChampion.clearCurrentTarget();
        }
    }
    else
    {
        m_enemyChampion.clearCurrentTarget();
    }
}

void Game::resolveEnemyChampionCombat()
{
    if (!m_enemyChampion.isAlive())
    {
        return;
    }

    Unit* target = m_enemyChampion.getCurrentTarget();
    if (target == nullptr)                          return;
    if (!m_enemyChampion.canKeepTarget(target))     return;
    if (!m_enemyChampion.canAttack())               return;

    if (m_enemyChampion.usesProjectileAttack())
    {
        spawnProjectileFromChampion(m_enemyChampion, *target,
                                    GameConstants::kEnemyProjectileSpeed,
                                    GameConstants::kEnemyProjectileRadius);
    }
    else
    {
        target->takeDamage(m_enemyChampion.getStats().attackDamage,
                           &m_enemyChampion);
    }

    m_enemyChampion.resetAttackTimer();
}

void Game::renderEnemyChampion() const
{
    // Same pattern as renderPlayerChampion: delegate to Champion::render
    // and draw a target-line indicator in the champion's team color.
    m_enemyChampion.render(m_renderer);

    if (!m_enemyChampion.isAlive()) return;

    const Unit* target = m_enemyChampion.getCurrentTarget();
    if (target == nullptr) return;

    const Vector2 a = m_enemyChampion.getCenter();
    const Vector2 b = target->getCenter();

    SDL_SetRenderDrawColor(m_renderer, 255, 200, 200,
                           GameConstants::kTargetLineAlpha);
    SDL_RenderDrawLineF(m_renderer, a.x, a.y, b.x, b.y);
}



void Game::spawnLaneTowers()
{
    // Shared tower stats for both teams.
    Stats towerStats;
    towerStats.maxHealth      = GameConstants::kTowerMaxHealth;
    towerStats.currentHealth  = GameConstants::kTowerMaxHealth;
    towerStats.attackDamage   = GameConstants::kTowerAttackDamage;
    towerStats.attackRange    = GameConstants::kTowerAttackRange;
    towerStats.attackCooldown = GameConstants::kTowerAttackCooldown;
    towerStats.armor          = GameConstants::kTowerArmor;
    towerStats.moveSpeed      = 0.0f; // towers don't move

    const Lane& lane = m_map.getLane();

    auto makeTower = [&](const Vector2& pos, Team team) {
        return std::make_unique<Tower>(
            pos, team, towerStats, GameConstants::kTowerAttackRange);
    };

    m_towers.push_back(makeTower(lane.getBlueOuterTowerPosition(), Team::Blue));
    m_towers.push_back(makeTower(lane.getBlueInnerTowerPosition(), Team::Blue));
    m_towers.push_back(makeTower(lane.getRedOuterTowerPosition(),  Team::Red));
    m_towers.push_back(makeTower(lane.getRedInnerTowerPosition(),  Team::Red));
}

void Game::updateTowers(const std::vector<Unit*>& activeUnits)
{
    // For each living tower: keep the current target if still valid,
    // otherwise pick a new one. Towers never move, so this is much
    // simpler than the champion AI no movement decisions, no state.
    for (auto& towerPtr : m_towers)
    {
        if (!towerPtr || !towerPtr->isAlive())
        {
            continue;
        }

        Tower& tower = *towerPtr;
        Unit* current = tower.getCurrentTarget();

        // "Aggro lock": stick with the current target until it dies or
        // leaves range. This is what prevents the twitchy frame-by-frame
        // target flipping the brief warned against. Towers only re-choose
        // when they must.
        if (!tower.canKeepTarget(current))
        {
            Unit* next = chooseTowerTarget(tower, activeUnits);
            tower.setCurrentTarget(next);
        }
    }
}

Unit* Game::chooseTowerTarget(const Tower& tower,
                              const std::vector<Unit*>& activeUnits) const
{
    // Two-pass scan: minions first, champions only if no minions in range.
    // This is the classic "minion shield" rule from MOBAs. One unit of
    // state, easy to explain, no edge cases.
    const Vector2 towerCenter = tower.getCenter();
    const Team towerTeam = tower.getTeam();
    const float range = tower.getAttackRadius();
    const float rangeSq = range * range;

    // Pass 1: nearest enemy minion in range
    Unit* bestMinion = nullptr;
    float bestMinionDistSq = rangeSq + 1.0f;

    // Pass 2 (fallback): nearest enemy champion in range
    Unit* bestChampion = nullptr;
    float bestChampionDistSq = rangeSq + 1.0f;

    for (Unit* candidate : activeUnits)
    {
        if (candidate == nullptr || !candidate->isAlive())  continue;
        if (candidate->getTeam() == towerTeam)              continue;
        if (candidate->getTeam() == Team::Neutral)          continue;

        const float distSq =
            towerCenter.distanceSquaredTo(candidate->getCenter());
        if (distSq > rangeSq)
        {
            continue;
        }

        switch (candidate->getUnitType())
        {
        case UnitType::Minion:
            if (distSq < bestMinionDistSq)
            {
                bestMinionDistSq = distSq;
                bestMinion = candidate;
            }
            break;

        case UnitType::Champion:
            if (distSq < bestChampionDistSq)
            {
                bestChampionDistSq = distSq;
                bestChampion = candidate;
            }
            break;

        default:
            // BaseCore and other types are ignored by towers.
            break;
        }
    }

    // Minions always beat champions. Only fall through to the champion
    // if there's truly no minion available.
    return (bestMinion != nullptr) ? bestMinion : bestChampion;
}

void Game::resolveTowerCombat()
{
    // Same shape as resolvePlayerChampionCombat / resolveEnemyChampionCombat.
    // If tower is alive, has a valid target, and is off cooldown, it
    // fires a projectile.
    for (auto& towerPtr : m_towers)
    {
        if (!towerPtr || !towerPtr->isAlive())
        {
            continue;
        }

        Tower& tower = *towerPtr;
        Unit* target = tower.getCurrentTarget();

        if (target == nullptr)                  continue;
        if (!tower.canKeepTarget(target))       continue;
        if (!tower.canAttack())                 continue;

        spawnProjectileFromTower(tower, *target);
        tower.resetAttackTimer();
    }
}

void Game::spawnProjectileFromTower(Tower& attacker, Unit& target)
{
    const Vector2 start = attacker.getCenter();
    const Vector2 targetCenter = target.getCenter();
    const Vector2 direction = (targetCenter - start).normalized();

    // Tower projectiles are flagged "heavy" so they render with the
    // siege-like highlight color visually distinguishable from champion
    // and caster-minion shots. Slower speed gives the player time to see
    // the shot coming and react.
    m_projectiles.emplace_back(
        start,
        direction * GameConstants::kTowerProjectileSpeed,
        attacker.getTeam(),
        attacker.getStats().attackDamage,
        GameConstants::kTowerProjectileRadius,
        /*heavyShot=*/true,
        &attacker
    );
}

void Game::cullDestroyedTowers()
{
    // Award gold for each destroyed tower before removal same pattern
    // as cullDeadMinions(). Tower gold is a flat 200 (structure bounty)
    // regardless of which tower, to keep this step's economy simple.
    for (auto& towerPtr : m_towers)
    {
        if (!towerPtr) continue;
        if (towerPtr->isAlive()) continue;

        tryAwardKillBounty(*towerPtr, GameConstants::kTowerGoldBounty);
    }

    // Destroyed towers are removed from m_towers. This stops them from
    // rendering, updating, attacking, and being considered as targets by
    // anyone all with a single erase. Structurally identical to
    // cullDeadMinions().
    auto newEnd = std::remove_if(
        m_towers.begin(),
        m_towers.end(),
        [](const std::unique_ptr<Tower>& tower)
        {
            return !tower || !tower->isAlive();
        });

    m_towers.erase(newEnd, m_towers.end());
}



int Game::countTowersForTeam(Team team) const
{
    int count = 0;
    for (const auto& tower : m_towers)
    {
        if (tower && tower->isAlive() && tower->getTeam() == team)
        {
            ++count;
        }
    }
    return count;
}

void Game::updateBaseAttackability()
{
    // A base can be damaged only once ALL of its team's towers have
    // fallen. Without this gating, champions could skip towers and
    // rush the nexus.
    const bool blueOpen = (countTowersForTeam(Team::Blue) == 0);
    const bool redOpen  = (countTowersForTeam(Team::Red)  == 0);

    m_blueBase.setAttackable(blueOpen);
    m_redBase.setAttackable(redOpen);
}

void Game::checkMatchEnd()
{
    // Don't re-trigger if we already transitioned (e.g. the other base
    // somehow gets destroyed in the same frame). First transition wins.
    if (m_gameState == GameState::Victory || m_gameState == GameState::Defeat)
    {
        return;
    }

    // Red base destroyed -> player wins.
    // Blue base destroyed -> player loses.
    // If both happened in one frame (astronomically unlikely), Victory
    // wins because we check it first.
    if (!m_redBase.isAlive())
    {
        m_gameState = GameState::Victory;
        std::cout << "RiftRogue: VICTORY - red base destroyed.\n";
    }
    else if (!m_blueBase.isAlive())
    {
        m_gameState = GameState::Defeat;
        std::cout << "RiftRogue: DEFEAT - blue base destroyed.\n";
    }
}

bool Game::isMatchActive() const
{
    return m_gameState == GameState::Running;
}

void Game::renderMatchEndOverlay() const
{
    // Semi-transparent full-screen tint. Green for victory (player won),
    // red for defeat. Alpha is low enough that the frozen match state
    // stays visible underneath gives the player a moment to read the
    // final board position before pressing R.
    //
    // A band across the middle (not full-screen) helps the tint read as
    // "intentional UI" rather than "something is wrong with rendering".
    if (m_gameState == GameState::Victory)
    {
        // Full-screen light green wash.
        SDL_FRect full{
            0.0f, 0.0f,
            static_cast<float>(m_windowWidth),
            static_cast<float>(m_windowHeight)
        };
        SDL_SetRenderDrawColor(m_renderer, 60, 200, 100,
                               GameConstants::kMatchEndOverlayAlpha);
        SDL_RenderFillRectF(m_renderer, &full);

        // Brighter horizontal band through the middle as a "banner".
        const float bandHeight = 80.0f;
        SDL_FRect band{
            0.0f,
            (m_windowHeight * 0.5f) - (bandHeight * 0.5f),
            static_cast<float>(m_windowWidth),
            bandHeight
        };
        SDL_SetRenderDrawColor(m_renderer, 30, 160, 70, 230);
        SDL_RenderFillRectF(m_renderer, &band);

        // Simple border around the band for polish.
        SDL_SetRenderDrawColor(m_renderer, 255, 255, 255, 255);
        SDL_RenderDrawRectF(m_renderer, &band);
    }
    else if (m_gameState == GameState::Defeat)
    {
        // Full-screen red wash.
        SDL_FRect full{
            0.0f, 0.0f,
            static_cast<float>(m_windowWidth),
            static_cast<float>(m_windowHeight)
        };
        SDL_SetRenderDrawColor(m_renderer, 200, 60, 60,
                               GameConstants::kMatchEndOverlayAlpha);
        SDL_RenderFillRectF(m_renderer, &full);

        // Dark red banner band.
        const float bandHeight = 80.0f;
        SDL_FRect band{
            0.0f,
            (m_windowHeight * 0.5f) - (bandHeight * 0.5f),
            static_cast<float>(m_windowWidth),
            bandHeight
        };
        SDL_SetRenderDrawColor(m_renderer, 160, 30, 30, 230);
        SDL_RenderFillRectF(m_renderer, &band);

        SDL_SetRenderDrawColor(m_renderer, 255, 255, 255, 255);
        SDL_RenderDrawRectF(m_renderer, &band);
    }
}



void Game::tryAwardKillBounty(Unit& deadUnit, int amount)
{
    // Centralized "someone died, pay the killer if they were a champion"
    // logic. Used by minion cull, tower cull, and champion-death detect.
    //
    // After paying, we clear the damager to ensure this kill only credits
    // once protecting against any hypothetical re-entry where the same
    // dead unit gets processed twice.
    Unit* killer = deadUnit.getLastDamager();
    if (killer == nullptr) return;
    if (killer->getUnitType() != UnitType::Champion) return;

    Champion* champ = static_cast<Champion*>(killer);
    if (!champ->isAlive()) return; // dead champions can't collect bounties

    champ->addGold(amount);
    deadUnit.clearLastDamager();
}

void Game::checkChampionKillBounty(Champion& victim)
{
    // A champion "just died" when it's not alive AND still has a non
    // null last damager. respawnNow() clears the damager on respawn,
    // so the bounty is only awarded once per death.
    if (victim.isAlive()) return;
    if (victim.getLastDamager() == nullptr) return;

    tryAwardKillBounty(victim, GameConstants::kChampionGoldBounty);
}



void Game::spawnAbilityQProjectile(Champion& attacker, Unit& target)
{
    // Q reuses the normal projectile pipeline - just bigger, faster,
    // and with its own damage value.
    const Vector2 start = attacker.getCenter();
    const Vector2 targetCenter = target.getCenter();
    const Vector2 direction = (targetCenter - start).normalized();

    m_projectiles.emplace_back(
        start,
        direction * GameConstants::kAbilityQProjectileSpeed,
        attacker.getTeam(),
        GameConstants::kAbilityQDamage,
        GameConstants::kAbilityQProjectileRadius,
        /*heavyShot=*/true,
        &attacker
    );
}

void Game::tryCastPlayerAbilityQ()
{
    if (!m_playerChampion.canCastQ()) return;

    // Q has a larger range than auto-attack, so we scan for a target
    // specifically at that range rather than using the current target.
    const std::vector<Unit*> activeUnits = collectActiveUnits();

    // Temporarily adopt Q range for target acquisition. Simplest
    // approach: scan manually with Q's range rather than piping a
    // range-override into choosePreferredTarget.
    const Vector2 center = m_playerChampion.getCenter();
    Unit* bestTarget = nullptr;
    float bestDistSq = GameConstants::kAbilityQRange * GameConstants::kAbilityQRange;
    for (Unit* candidate : activeUnits)
    {
        if (candidate == nullptr || candidate == &m_playerChampion) continue;
        if (!candidate->isAlive()) continue;
        if (candidate->getTeam() == m_playerChampion.getTeam()) continue;
        if (candidate->getTeam() == Team::Neutral) continue;

        const float distSq = center.distanceSquaredTo(candidate->getCenter());
        if (distSq <= bestDistSq)
        {
            bestDistSq = distSq;
            bestTarget = candidate;
        }
    }

    if (bestTarget == nullptr) return;

    if (m_playerChampion.tryCastQ())
    {
        spawnAbilityQProjectile(m_playerChampion, *bestTarget);
    }
}

void Game::tryCastPlayerAbilityE()
{
    // E is an instant self-buff; Champion::tryCastE handles everything.
    m_playerChampion.tryCastE();
}
