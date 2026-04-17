#ifndef RIFTROGUE_GAME_H
#define RIFTROGUE_GAME_H

#include <SDL.h>
#include <memory>
#include <string>
#include <vector>

#include "core/GameState.h"
#include "entities/BaseCore.h"
#include "entities/Champion.h"
#include "entities/Minion.h"
#include "entities/Projectile.h"
#include "entities/Tower.h"
#include "systems/ChampionAIController.h"
#include "systems/CombatSystem.h"
#include "systems/HUD.h"
#include "systems/Map.h"
#include "systems/Shop.h"
#include "systems/WaveManager.h"

class Game
{
public:
    Game();
    ~Game();

    // Disable copy/move: Game owns SDL resources and should only exist
    // as a single instance tied to the main() scope.
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    bool initialize(const std::string& title, int width, int height);
    void run();
    void shutdown();

    // Read-only accessors used by the HUD.
    const Champion& getPlayerChampion() const { return m_playerChampion; }
    const Champion& getEnemyChampion() const  { return m_enemyChampion; }
    const BaseCore& getBlueBase() const       { return m_blueBase; }
    const BaseCore& getRedBase() const        { return m_redBase; }
    const Shop& getShop() const               { return m_shop; }
    float getMatchTimeSeconds() const         { return m_matchTimeSeconds; }
    GameState getGameState() const            { return m_gameState; }
    int getWindowWidth() const                { return m_windowWidth; }
    int getWindowHeight() const               { return m_windowHeight; }

private:
    void processInput();
    void update(float deltaTime);
    void render();
    bool isRunning() const;

    void resetMatch();

    // Update phases, called in order from update().
    std::vector<Unit*> collectActiveUnits() const;
    void updatePlayerChampion(float deltaTime, const std::vector<Unit*>& activeUnits);
    void updateEnemyChampion(float deltaTime, const std::vector<Unit*>& activeUnits);
    void updateMinionAI(const std::vector<Unit*>& activeUnits);
    void updateTowers(const std::vector<Unit*>& activeUnits);
    void updateBaseAttackability();
    void applyMinionSeparation();
    void resolveMinionCombat();
    void resolvePlayerChampionCombat();
    void resolveEnemyChampionCombat();
    void resolveTowerCombat();
    void updateProjectiles(float deltaTime);
    void resolveProjectileHits();
    void cullDeadMinions();
    void cullInactiveProjectiles();
    void cullDestroyedTowers();
    void checkMatchEnd();

    // Render phases
    void renderStructures() const;
    void renderTowers() const;
    void renderBases() const;
    void renderTargetLines() const;
    void renderPlayerChampion() const;
    void renderEnemyChampion() const;
    void renderMatchEndOverlay() const;

    // AI / combat helpers
    void spawnProjectileFromMinion(Minion& attacker, Unit& target);
    void spawnProjectileFromChampion(Champion& attacker, Unit& target, float speed, float radius);
    void spawnAbilityQProjectile(Champion& attacker, Unit& target);
    void spawnProjectileFromTower(Tower& attacker, Unit& target);
    Unit* choosePreferredTarget(Unit& attacker, const std::vector<Unit*>& activeUnits) const;
    Unit* chooseTowerTarget(const Tower& tower, const std::vector<Unit*>& activeUnits) const;
    const Minion* findNearestFrontlineAnchor(const Minion& minion) const;
    float clampLaneY(float y) const;

    // Input helpers
    void updatePlayerMoveDirectionFromKeyboard();
    void tryCastPlayerAbilityQ();
    void tryCastPlayerAbilityE();

    // Setup helpers
    void spawnLaneTowers();

    // Match-state helpers
    bool isMatchActive() const;  // true only while gameplay should run
    int countTowersForTeam(Team team) const;

    // Award `amount` gold to `deadUnit`'s last damager, if a champion.
    // Clears the damager afterwards so the same kill can't pay twice.
    void tryAwardKillBounty(Unit& deadUnit, int amount);
    void checkChampionKillBounty(Champion& victim);

private:
    SDL_Window* m_window;
    SDL_Renderer* m_renderer;

    int m_windowWidth;
    int m_windowHeight;

    bool m_initialized;
    GameState m_gameState;

    float m_matchTimeSeconds;

    Map m_map;
    WaveManager m_waveManager;
    CombatSystem m_combatSystem;

    std::vector<std::unique_ptr<Minion>> m_minions;
    std::vector<Projectile> m_projectiles;

    // Player champion
    Champion m_playerChampion;

    // Keyboard state for this frame's movement input.
    bool m_keyW;
    bool m_keyA;
    bool m_keyS;
    bool m_keyD;

    // Enemy champion and its AI controller, decision making is split
    // out from the champion itself so the champion stays a plain Unit.
    Champion m_enemyChampion;
    ChampionAIController m_enemyAI;

    // Four lane towers (blue inner+outer, red inner+outer). unique_ptr
    // so destroyed towers can be erased cleanly.
    std::vector<std::unique_ptr<Tower>> m_towers;

    // Nexus per team. Only attackable once all of that team's towers
    // are down; updateBaseAttackability() refreshes the flag each frame.
    BaseCore m_blueBase;
    BaseCore m_redBase;

    HUD m_hud;
    Shop m_shop;
};

#endif
