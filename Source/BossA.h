#pragma once
#include "axmol.h"

// boss animation
// boss hit feedback
//  boss score update
// boss will shoot

USING_NS_AX;
// Replace the incorrect usage of CREATE_FUNC with the correct macro usage
class BossA : public Sprite
{
public:
    static BossA* create();
    bool init() override;
    void DeathAnimation();
    void shoot();
    void spit();
    void createAnimation();
    void startAttack();
    void takeDamage(float damage);
    void attachHealthBar();
    bool _isDying = false;
    bool _stopSpitting = false;

public:  // variables or properties that boss needs ?
    Sprite* _healthBarBase = nullptr;

    float _maxHealth              = 50.0f;
    float _currentHealth          = _maxHealth;
    ProgressTimer* _healthBarFill = nullptr;
};
