#include "InputController.h"

InputController* InputController::create()
{
    InputController* inputController = new (std::nothrow) InputController();
    if (inputController && inputController->init())
    {
        inputController->autorelease();
        return inputController;
    }
    AX_SAFE_DELETE(inputController);
    return nullptr;
}

bool InputController::init()
{  // Touch listener
    _touchListener                     = EventListenerTouchAllAtOnce::create();
    _touchListener->onTouchesBegan     = AX_CALLBACK_2(InputController::onTouchesBegan, this);
    _touchListener->onTouchesMoved     = AX_CALLBACK_2(InputController::onTouchesMoved, this);
    _touchListener->onTouchesEnded     = AX_CALLBACK_2(InputController::onTouchesEnded, this);
    _touchListener->onTouchesCancelled = AX_CALLBACK_2(InputController::onTouchesEnded, this);

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(_touchListener, this);

    // Keyboard listener
    _keyboardListener                = EventListenerKeyboard::create();
    _keyboardListener->onKeyPressed  = AX_CALLBACK_2(InputController::onKeyPressed, this);
    _keyboardListener->onKeyReleased = AX_CALLBACK_2(InputController::onKeyReleased, this);

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(_keyboardListener, this);
    scheduleUpdate();
    return true;
}

void InputController::update(float dt) {
    // Smooth decay when finger stops
    _moveDelta *= 0.85f;

    if (_moveDelta.length() < 0.1f)
        _moveDelta = Vec2::ZERO;
}

void InputController::onTouchesBegan(const std::vector<Touch*>& touches, Event* event)
{
    if (touches.empty())
        return;

    _touchActive  = true;
    _lastTouchPos = touches[0]->getLocation();
     _startRequested = true;  // 🔑 SIGNAL GAME START
}

void InputController::onTouchesMoved(const std::vector<Touch*>& touches, Event* event)
{
    if (!_touchActive || touches.empty())
        return;

    Vec2 currentPos = touches[0]->getLocation();
    Vec2 delta      = currentPos - _lastTouchPos;

    float len = delta.length();
    // 🛑 Dead-zone
    if (len < 2.0f)
    {
        _moveDelta = Vec2::ZERO;
        return;
    }

    // 🔒 Clamp max movement
    float maxLen     = 40.0f;
    float clampedLen = clampf(len, 0.0f, maxLen);
    delta *= (clampedLen / len);

    // 🎮 Desired movement
    float inertia = 0.9f;
     Vec2 targetDelta = delta * inertia * _touchSensitivity;

    // smooth toward it (floaty feel)
    _moveDelta = _moveDelta.lerp(targetDelta, 0.15f);
    _lastTouchPos = currentPos;
}

void InputController::onTouchesEnded(const std::vector<Touch*>& touches, Event* event)
{
    _touchActive = false;
    _moveDelta   = Vec2::ZERO;
}

void InputController::onKeyPressed(EventKeyboard::KeyCode key, Event* event)
{
    if (key == EventKeyboard::KeyCode::KEY_UP_ARROW)
        _keyUp = true;
    if (key == EventKeyboard::KeyCode::KEY_DOWN_ARROW)
        _keyDown = true;
    if (key == EventKeyboard::KeyCode::KEY_LEFT_ARROW)
        _keyLeft = true;
    if (key == EventKeyboard::KeyCode::KEY_RIGHT_ARROW)
        _keyRight = true;
}

void InputController::onKeyReleased(EventKeyboard::KeyCode key, Event* event)
{
    if (key == EventKeyboard::KeyCode::KEY_UP_ARROW)
        _keyUp = false;
    if (key == EventKeyboard::KeyCode::KEY_DOWN_ARROW)
        _keyDown = false;
    if (key == EventKeyboard::KeyCode::KEY_LEFT_ARROW)
        _keyLeft = false;
    if (key == EventKeyboard::KeyCode::KEY_RIGHT_ARROW)
        _keyRight = false;
}

Vec2 InputController::getMoveDelta()
{
    Vec2 delta = _moveDelta;

    float keyboardSpeed = 300.0f;

    if (_keyUp)
        delta.y += keyboardSpeed;
    if (_keyDown)
        delta.y -= keyboardSpeed;
    if (_keyLeft)
        delta.x -= keyboardSpeed;
    if (_keyRight)
        delta.x += keyboardSpeed;
    _moveDelta = Vec2::ZERO;  // 🔑 CONSUME IT

    if (_keyEscape)
        Director::getInstance()->end();

    return delta;
}

bool InputController::isFiring()
{
    return false;
}

bool InputController::isExitRequested() const
{
    return _keyEscape;
}
