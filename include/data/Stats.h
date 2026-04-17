#ifndef RIFTROGUE_STATS_H
#define RIFTROGUE_STATS_H

struct Stats
{
    float maxHealth = 100.0f;
    float currentHealth = 100.0f;

    float maxMana = 0.0f;
    float currentMana = 0.0f;

    float attackDamage = 10.0f;
    float attackRange = 50.0f;
    float attackCooldown = 1.0f;
    float moveSpeed = 0.0f;
    float armor = 0.0f;
};

#endif
