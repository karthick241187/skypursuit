#include "PowerUp.h"
#include "WorldScene.h"  // For accessing scene methods (e.g., apply power-up)

PowerUp* PowerUp::create(PowerUpType type)
{
    auto p = new (std::nothrow) PowerUp();
    if (p && p->initWithType(type))
    {
        p->autorelease();
        return p;
    }
    AX_SAFE_DELETE(p);
    return nullptr;
}

bool PowerUp::initWithType(PowerUpType type)
{
    if (!Sprite::init())
        return false;

    _type = type;

    setupVisual();
   
    startFloatingAnimation();
    setupPhysics();
    return true;
}

void PowerUp::setupVisual()
{
    std::string frameName;
    switch (_type)
    {
    case PowerUpType::SPREAD_FIRE:
        frameName = "__bronze_coin_fly_up_down_movement_014.png";  // Your sprite frame
        break;
    case PowerUpType::SHIELD:
        frameName = "__gold_coin_fly_up_down_movement_004.png";
        break;
    case PowerUpType::SPEED_BOOST:
        frameName = "__silver_coin_fly_up_down_movement_014.png";
        break;
    case PowerUpType::EXTRA_LIFE:
        frameName = "sun.png";
        break;
    }

    if (!initWithSpriteFrameName(frameName))
    {
        AXLOG("PowerUp sprite frame not found: %s", frameName.c_str());
    }

   // setScale(1.5f);  // Make them pop!
}

void PowerUp::setupPhysics()
{
    auto size = getContentSize();
    _body     = PhysicsBody::createCircle(size.width / 2 * getScale());
    _body->setDynamic(false);
    _body->setCategoryBitmask(POWERUP_BIT);    // Define in your bitmask header
    _body->setCollisionBitmask(0);             // No collision
    _body->setContactTestBitmask(PLAYER_BIT);  // Only detect contact with player
   setPhysicsBody(_body);
 
}

void PowerUp::startFloatingAnimation()
{
    // Gentle up/down float + slow spin
    auto move = MoveBy::create(1.5f, Vec2(0, 20));
    auto seq  = Sequence::create(move, move->reverse(), nullptr);
    runAction(RepeatForever::create(seq));

    runAction(RepeatForever::create(RotateBy::create(4.0f, 360)));
}

void PowerUp::activate()
{
    // Called when player touches it
    auto scene = dynamic_cast<WorldScene*>(getScene());
    if (!scene)
        return;

    switch (_type)
    {
    case PowerUpType::SPREAD_FIRE:
        scene->_fireMode     = FireMode::SPREAD;
        scene->_powerUpTimer = 10.0f;  // 10 seconds duration
        AudioEngine::play2d("sfx_powerup_spread.wav");
        break;

    case PowerUpType::SHIELD:
        //    scene->activateShield();  // You'll implement this
        break;

    case PowerUpType::SPEED_BOOST:
        scene->_planeMoveSpeed *= 1.5f;
        scene->scheduleOnce([](float dt) {
            auto ws = dynamic_cast<WorldScene*>(Director::getInstance()->getRunningScene());
            if (ws)
                ws->_planeMoveSpeed /= 1.5f;
        }, 8.0f, "end_speed_boost");
        break;

    case PowerUpType::EXTRA_LIFE:
        scene->addLife();
        break;
    }

    scene->clearCurrentPowerUp();  // ← Add this method
    // Visual feedback
    runAction(Sequence::create(ScaleTo::create(0.2f, 2.0f), FadeOut::create(0.2f), RemoveSelf::create(), nullptr));

}
