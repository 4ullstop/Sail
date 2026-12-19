#if !defined SCRIPTING_H

struct health
{
    r32 maxHealth;
    r32 minHealth;
    r32 currentHealth;
    r32 appliedDamage;
    r32 healthPercentage;

    v2 healthBarLocation;
    bool32 hideHealthBar;
};

inline health
InitHealthComponent(r32 minHealth, r32 maxHealth, v2 position, bool32 hideHealth)
{
    health result = {};
    result.minHealth = minHealth;
    result.maxHealth = maxHealth;
    result.currentHealth = maxHealth;
    result.healthPercentage = 1.0f;
    result.healthBarLocation = position;
    result.hideHealthBar = hideHealth;
    return(result);
}

inline health
InitHealthComponent(r32 minHealth, r32 maxHealth, v2 position)
{
    return(InitHealthComponent(minHealth, maxHealth, position, false));
}

internal health
UpdateHealthComponent(health healthComp)
{
    health result = {};
    result.maxHealth = healthComp.maxHealth;
    result.minHealth = healthComp.minHealth;
    r32 c = healthComp.currentHealth - healthComp.appliedDamage;
    result.currentHealth = c > 0 ? c : 0.0f;
    result.healthPercentage = result.currentHealth / result.maxHealth;
    result.healthBarLocation = healthComp.healthBarLocation;
    result.hideHealthBar = healthComp.hideHealthBar;
    return(result);
}

internal health
UpdateHealthComponent(health healthComp, r32 damageDealt)
{
    healthComp.appliedDamage = damageDealt;
    return(UpdateHealthComponent(healthComp));
}


#define SCRIPTING_H
#endif
