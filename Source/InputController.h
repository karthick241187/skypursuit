#pragma once
#include "axmol.h"

USING_NS_AX;

class InputController : public Node
{
public:
    static InputController* create();
    bool init() override;
    void update(float dt) override;

public:
    // Intent API (WorldScene will read this)
    bool isFiring();  // multi-touch or key
    Vec2 getMoveDelta();  // drag delta (per frame)
    bool isExitRequested() const;

private:  // touch state
    Vec2 _lastTouchPos;
    bool _touchActive = false;
    Vec2 _moveDelta;
    float _touchSensitivity = 1.0f;


private:
    bool _keyUp     = false;
    bool _keyDown   = false;
    bool _keyLeft   = false;
    bool _keyRight  = false;
    bool _keyEscape = false;

    bool _startRequested = false;

private:  // Listeners
    EventListenerTouchAllAtOnce* _touchListener;
    EventListenerKeyboard* _keyboardListener;

private:  // Handlers
    void onTouchesBegan(const std::vector<Touch*>& touches, Event* event);
    void onTouchesMoved(const std::vector<Touch*>& touches, Event* event);
    void onTouchesEnded(const std::vector<Touch*>& touches, Event* event);

    void onKeyPressed(EventKeyboard::KeyCode key, Event* event);
    void onKeyReleased(EventKeyboard::KeyCode key, Event* event);

    public: //helpers   
    bool isStartRequested() const { return _startRequested; }
    void consumeStartRequest() { _startRequested = false; }
};
