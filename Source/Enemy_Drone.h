#pragma once
#include "axmol.h"
#include "Settings.h"
#include "audio/AudioEngine.h"
#include "FormationManager.h"

USING_NS_AX;

class Enemy_Drone : public Sprite
{
public:  // Methods
    static Enemy_Drone* create();
    bool init() override;
    void shoot();  // Optional: schedule shooting
    void onHit();
    void takeDamage(float damage);

public:
    FormationManager* formationManager = nullptr;
    ProgressTimer* _healthBarFill      = nullptr;  // Red line (progresses 0-100%)
    Sprite* _healthBarBase             = nullptr;
    int waveId                         = -1;
    bool isDying() const { return _isDying; }

private:                    // Variables
    void update(float dt);  // For individual behaviors
    bool _reportedDeath = false;
    bool _isDying       = false;

private:  // healthbar variables
    float _maxHealth     = 100.0f;
    float _currentHealth = 100.0f;
};
