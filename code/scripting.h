#if !defined SCRIPTING_H

struct health
{
    r32 maxHealth;
    r32 minHealth;
    r32 currentHealth;
    r32 appliedDamage;
    r32 healthPercentage;

    v2 healthBarLocation;
};

inline health
InitHealthComponent(r32 minHealth, r32 maxHealth, v2 position)
{
    health result = {};
    result.minHealth = minHealth;
    result.maxHealth = maxHealth;
    result.currentHealth = maxHealth;
    result.healthPercentage = 1.0f;
    result.healthBarLocation = position;
    return(result);
}

#define SCRIPTING_H
#endif
