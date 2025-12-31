#pragma once
#include "axmol.h"
#include "Settings.h"
#include "audio/AudioEngine.h"

 
USING_NS_AX;

class Enemy_Drone : public Sprite
{
public:  // Variables


public:  // Methods
    CREATE_FUNC(Enemy_Drone);
    bool init() override;
    void shoot();  // Optional: schedule shooting
    void onHit();
    void die();
    bool isDying() const { return _isDying; }

private:                    // Variables
    void update(float dt);  // For individual behaviors
    bool _isDying = false;
};
