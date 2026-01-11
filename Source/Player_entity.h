#pragma once
#include "Plane_BaseClass.h"

class Player_entity : public Plane_BaseClass
{
public:
 static    Player_entity* create();
    bool init() override;
    void idle();
    void stop();
    void fly();
    int _PlayerplaneId = -1;
 
private:
    Action* _idle;
    Action* _swing;
    Action* _fly;
    ParticleFire* _thruster = nullptr;
};
