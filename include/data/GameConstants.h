#ifndef RIFTROGUE_GAMECONSTANTS_H
#define RIFTROGUE_GAMECONSTANTS_H

// Centralized gameplay constants. Keep tunables here so designers/testers
// only need to edit one place. Grouped by subsystem.

namespace GameConstants
{
    // Numerical safety
    // Length below which a Vector2 is treated as zero. Prevents NaN from
    // normalizing a nearly-zero vector when two units stack perfectly.
    constexpr float kVectorEpsilon = 1.0e-5f;

    // Match / loop
    // Clamp applied to deltaTime. Prevents huge physics steps after a pause
    // or a slow frame (e.g. dragging the window).
    constexpr float kMaxDeltaTime = 0.05f;

    // Minion sizes
    constexpr float kMeleeMinionSize  = 24.0f;
    constexpr float kCasterMinionSize = 20.0f;
    constexpr float kSiegeMinionSize  = 30.0f;

    // Minion movement
    // Speed multiplier when moving toward a desired position (vs. advancing
    // straight down the lane).
    constexpr float kFormationSpeedMultiplier     = 0.65f;
    constexpr float kRepositioningSpeedMultiplier = 0.85f;

    // Targeting / combat
    // Extra range tolerance when deciding whether to keep an existing target.
    // Prevents rapid target-thrashing as units move in and out of exact range.
    constexpr float kTargetKeepRangeBonus    = 28.0f;
    constexpr float kTargetAcquireRangeBonus = 24.0f;

    // Target scoring weights in Game::choosePreferredTarget.
    constexpr float kTargetScoreDxWeight = 1.6f;
    constexpr float kTargetScoreDyWeight = 0.8f;

    // Role-preference bonuses (higher = less preferred). Zero means "most
    // preferred target of this role".
    constexpr float kMeleePrefersCasterScore   = 25.0f;
    constexpr float kMeleePrefersSiegeScore    = 40.0f;
    constexpr float kCasterPrefersCasterScore  = 15.0f;
    constexpr float kCasterPrefersSiegeScore   = 28.0f;

    // Formation offsets (AI target-relative positioning)
    constexpr float kMeleeAttackOffsetX       = 42.0f;
    constexpr float kMeleeAttackOffsetYScale  = 0.25f;
    constexpr float kCasterAnchorOffsetX      = 34.0f;
    constexpr float kCasterFallbackOffsetX    = 95.0f;
    constexpr float kCasterFormingOffsetX     = 36.0f;
    constexpr float kCasterVerticalSpread     = 15.0f;
    constexpr float kSiegeAnchorOffsetX       = 72.0f;
    constexpr float kSiegeFallbackOffsetX     = 120.0f;

    // Lane bounds
    // Vertical padding for the playable area inside the lane rectangle.
    constexpr float kLaneTopPadding    = 12.0f;
    constexpr float kLaneBottomPadding = 36.0f;

    // Separation / collision resolution
    constexpr float kAllySameWaveMinDx   = 18.0f;
    constexpr float kAllySameWaveMinDy   = 18.0f;
    constexpr float kAllyYAdjustment     = 3.0f;
    constexpr float kRoleSpacingX        = 24.0f;
    constexpr float kEnemyOverlapDx      = 16.0f;
    constexpr float kEnemyOverlapDy      = 22.0f;

    // Projectiles
    constexpr float kProjectileSpeedRanged = 230.0f;
    constexpr float kProjectileSpeedSiege  = 180.0f;
    constexpr float kProjectileRadiusRanged = 3.5f;
    constexpr float kProjectileRadiusSiege  = 5.5f;
    // Offscreen margin before a projectile is considered "gone".
    constexpr float kProjectileCullMargin  = 80.0f;

    // Rendering
    constexpr int kWindowBgR = 30;
    constexpr int kWindowBgG = 30;
    constexpr int kWindowBgB = 40;

    constexpr int kLaneR = 95;
    constexpr int kLaneG = 95;
    constexpr int kLaneB = 95;

    // Structures (base, towers)
    constexpr float kBaseWidth    = 56.0f;
    constexpr float kBaseHeight   = 96.0f;
    constexpr float kTowerWidth   = 34.0f;
    constexpr float kTowerHeight  = 68.0f;

    constexpr float kChampionSize = 36.0f;

    // Player champion (starter stats).
    // Tuned so the player feels stronger than a single minion but can't
    // one-shot a wave.
    constexpr float kPlayerChampionMaxHealth    = 580.0f;
    constexpr float kPlayerChampionMaxMana      = 280.0f;
    constexpr float kPlayerChampionAttackDamage = 55.0f;
    constexpr float kPlayerChampionAttackRange  = 175.0f;
    constexpr float kPlayerChampionAttackCooldown = 0.65f;
    constexpr float kPlayerChampionMoveSpeed    = 330.0f;
    constexpr float kPlayerChampionArmor        = 20.0f;

    // Projectile parameters for the champion's auto-attack.
    constexpr float kPlayerProjectileSpeed  = 520.0f;
    constexpr float kPlayerProjectileRadius = 4.5f;

    // Enemy AI champion
    // Same stats as the player for a fair 1v1. Kept separate so the AI
    // can be tuned independently.
    constexpr float kEnemyChampionMaxHealth     = 580.0f;
    constexpr float kEnemyChampionMaxMana       = 280.0f;
    constexpr float kEnemyChampionAttackDamage  = 55.0f;
    constexpr float kEnemyChampionAttackRange   = 175.0f;
    constexpr float kEnemyChampionAttackCooldown = 0.65f;
    constexpr float kEnemyChampionMoveSpeed     = 310.0f; // slightly slower than player
    constexpr float kEnemyChampionArmor         = 20.0f;

    constexpr float kEnemyProjectileSpeed  = 500.0f;
    constexpr float kEnemyProjectileRadius = 4.5f;

    // AI behavior thresholds
    // Hysteresis: enter retreat below 35% HP, exit retreat above 55%.
    // Gap prevents oscillation when grazing the threshold.
    constexpr float kAIRetreatEnterRatio = 0.35f;
    constexpr float kAIRetreatExitRatio  = 0.55f;

    // The AI will aggress the player only if no allied minion is within
    // this distance behind the player prevents suicidal dives into
    // unfriendly wave territory.
    constexpr float kAIPlayerDiveSupportRadius = 240.0f;

    // The AI will "hold position" (not advance) if its nearest allied
    // minion is farther than this, waiting for backup.
    constexpr float kAIMaxLeadDistance = 160.0f;

    // Towers
    // Towers are high damage, long range, high HP structures. Values are
    // tuned so a champion taking 2-3 tower shots is in real danger, while
    // minions typically die in one this gives the lane real structure
    // pressure without being one shot oppressive to champions.
    constexpr float kTowerMaxHealth     = 3500.0f;
    constexpr float kTowerAttackDamage  = 155.0f;
    constexpr float kTowerAttackRange   = 280.0f;
    constexpr float kTowerAttackCooldown = 1.0f;
    constexpr float kTowerArmor         = 40.0f;

    // Tower projectiles are slower and larger than champion/minion ones
    // so the player has a readable window to see "a tower shot is coming"
    // and step out of the way if it was aimed at a minion they were near.
    constexpr float kTowerProjectileSpeed  = 380.0f;
    constexpr float kTowerProjectileRadius = 6.0f;

    // Base / Nexus
    // The final objective. A bit tougher than a tower so it isn't a
    // trivial mop-up once the first tower falls, but not so much that
    // a match drags on after the gating condition is met.
    constexpr float kBaseMaxHealth = 4000.0f;
    constexpr float kBaseArmor     = 40.0f;

    // Gold bounties
    // Minion gold values already live on Minion::getGoldValue(). These
    // extra bounties are for structure and champion kills.
    constexpr int kTowerGoldBounty    = 200;
    constexpr int kChampionGoldBounty = 300;

    // Shop / items
    // Minimum attack cooldown floor stacking Haste Boots can't reduce
    // a champion below this. Prevents buying a thousand boots and
    // creating an infinite-fire-rate exploit.
    constexpr float kMinimumAttackCooldown = 0.2f;

    // Abilities: Q (Power Bolt)
    // A strong single-target projectile. Uses the existing projectile
    // pipeline so it's team-tagged, collides correctly, and respects
    // friendly fire rules for free.
    constexpr float kAbilityQCooldown      = 3.0f;
    constexpr float kAbilityQManaCost      = 50.0f;
    constexpr float kAbilityQDamage        = 130.0f;
    constexpr float kAbilityQRange         = 420.0f;
    constexpr float kAbilityQProjectileSpeed  = 680.0f;
    constexpr float kAbilityQProjectileRadius = 7.0f;

    // Abilities: E (Battle Surge)
    // Instant self-buff: stacking damage and move-speed for a short
    // window. Doesn't damage anyone directly; changes stats for
    // kBattleSurgeDuration seconds, then restores them.
    constexpr float kAbilityECooldown        = 8.0f;
    constexpr float kAbilityEManaCost        = 70.0f;
    constexpr float kBattleSurgeDuration     = 4.0f;
    constexpr float kBattleSurgeMoveBonus    = 180.0f;  // +move speed
    constexpr float kBattleSurgeDamageBonus  = 30.0f;   // +auto-attack dmg

    // Mana regen
    // Flat per-second mana regen for champions. Slow enough that you
    // can't spam abilities off mana alone, fast enough that a Q comes
    // back naturally every few seconds if you conserve.
    constexpr float kChampionManaRegenPerSecond = 8.0f;

    // Out-of-combat HP regen. A champion that hasn't taken damage for
    // kOutOfCombatDelay seconds heals at kChampionHealthRegenPerSecond.
    constexpr float kChampionHealthRegenPerSecond = 18.0f;
    constexpr float kOutOfCombatDelay             = 5.0f;

    // Match-end overlay
    // Semi-transparent color blend drawn over the whole scene when the
    // match ends. Green for victory, red for defeat. Alpha is low so
    // the underlying game state stays visible behind the overlay.
    constexpr int kMatchEndOverlayAlpha = 120;

    // Target-line visualization (readability aid)
    constexpr int kTargetLineAlpha = 90;
}

#endif
