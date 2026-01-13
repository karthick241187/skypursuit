//
// Created by oscar on 3/12/2024.
//

#ifndef FLAPPYBIRD_WELCOMESCENE_H
#define FLAPPYBIRD_WELCOMESCENE_H

#include "axmol.h"
#include "Player_entity.h"
using namespace ax;

class WelcomeScene :public ax::Scene
{
public:
    bool _canStart = false;

    bool init() override;
    void update(float delta) override;
     void scrollGround();
    EventListenerKeyboard* _keyboardListener;
    //touch interface
    void keylistener();
    void onKeyPress(EventKeyboard::KeyCode keyCode, Event* event);
    void sceneTransition();
    bool keyEscape = false;
    int _MenuMusicID;
    void keypressEvents(bool keyEscape);
    void createmenu();
    Size _visibleSize;
    Player_entity* _playerPlane;
    //keyboard interface
private:
    ax::Sprite* _ground[3];

    public: //inspector
   /* virtual void onEnter() override;
    virtual void onExit() override;*/
};


#endif //FLAPPYBIRD_WELCOMESCENE_H
