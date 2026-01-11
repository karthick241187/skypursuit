#pragma once
#include "axmol.h"
#include "Settings.h"
#include "GameEnums.h"

 
class WorldScene;

USING_NS_AX;

 
class PowerUp : public Sprite
{
public:
    static PowerUp* create(PowerUpType type);

    bool initWithType(PowerUpType type);

    void activate();  // Called when player collects it


    PowerUpType getType() const { return _type; }

private:
    PowerUpType _type;

    // Physics
    PhysicsBody* _body = nullptr;

    // Visual
    void setupVisual();
    void setupPhysics();
    void startFloatingAnimation();
    void addGlow();


};
