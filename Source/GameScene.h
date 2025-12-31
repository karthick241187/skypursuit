#pragma once
#include "axmol.h"
#include "Formation.h"
#include "Enemy_Drone.h"

USING_NS_AX;

class GameScene : public Scene
{
public:
    virtual bool init() override;
    CREATE_FUNC(GameScene);
     bool onKeyPressed(EventKeyboard::KeyCode keyCode, Event*);
    Formation* _formation = nullptr;
};
