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
    // 🔑 Formation tracking (set by Formation::create())
    FormationManager* formationManager = nullptr;
    int waveId                         = -1;

    // Health bar UI
    ProgressTimer* _healthBarFill = nullptr;  // Red line (progresses 0-100%)
    Sprite* _healthBarBase        = nullptr;

    // Death tracking
    bool isDying() const { return _isDying; }
    bool _reportedDeath = false;  // 🔑 Prevents double-reporting
    bool _isDying       = false;

private:                    // Variables
    void update(float dt);  // For individual behaviors

private:  // Health system
    float _maxHealth     = 200.0f;
    float _currentHealth = _maxHealth;
};
