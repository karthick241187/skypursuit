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
        frameName = "Pickup_2_A_Small_NoLight.png";  // Your sprite frame
        break;
    case PowerUpType::DOUBLE_SHOT:
        frameName = "Pickup_2_B_Small_NoLight.png";
        break;
    case PowerUpType::RAPID_FIRE:
        frameName = "Pickup_3_A_Small_NoLight.png";
        break;
    case PowerUpType::TRIPLE_SHOT:
        frameName = "Pickup_3_D_Small_NoLight.png";
        break;
    default:
        AXLOG("Invalid PowerUpType: %d", (int)_type);
        frameName = "Boss_1_A_Small_NoLight.png";  // must exist
        break;
    }

    AXASSERT(!frameName.empty(), "PowerUp frameName EMPTY");
    initWithSpriteFrameName(frameName);


    auto winSize = Director::getInstance()->getWinSize();
    float scale  = winSize.width / 720.0f;  // assuming 720 design width
    setScale(1.2f * scale);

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
    _body->setVelocity(Vec2(0, -120.0f));
}

void PowerUp::startFloatingAnimation()
{
    // Gentle up/down float + slow spin
    auto move = MoveBy::create(1.2f, Vec2(0, 30));

    auto seq  = Sequence::create(move, move->reverse(), nullptr);
    runAction(RepeatForever::create(seq));

 auto tilt = Sequence::create(RotateTo::create(0.6f, -5), RotateTo::create(0.6f, 5), nullptr);
    runAction(RepeatForever::create(tilt));
}

void PowerUp::activate()
{
    auto scene = dynamic_cast<WorldScene*>(getScene());
    if (!scene)
        return;

    switch (_type)
    {
    case PowerUpType::SPREAD_FIRE:
        scene->applyFireMode(FireMode::SPREAD, 10.0f);
        AudioEngine::play2d("sfx_Laser_Normal_D");
        break;

    case PowerUpType::TRIPLE_SHOT:
        scene->applyFireMode(FireMode::TRIPLE, 12.0f);
        AudioEngine::play2d("sfx_Laser_Normal_D");
        break;

    case PowerUpType::RAPID_FIRE:
        scene->applyFireMode(FireMode::RAPID, 10.0f);
        AudioEngine::play2d("sfx_Laser_Normal_D");
        break;
    case PowerUpType::DOUBLE_SHOT:
        scene->applyFireMode(FireMode::DOUBLE, 10.0f);
        AudioEngine::play2d("sfx_Laser_Normal_D");
        break;
    }

    scene->clearCurrentPowerUp();  // ← Add this method
    // Visual feedback
    runAction(Sequence::create(ScaleTo::create(0.2f, 2.0f), FadeOut::create(0.2f), RemoveSelf::create(), nullptr));
}
