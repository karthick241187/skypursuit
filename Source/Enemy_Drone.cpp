#include "Enemy_Drone.h"
#include "WorldScene.h"


// Enemy.cpp
bool Enemy_Drone::init()
{
    // Initialize THIS sprite with the first frame
    if (!Sprite::initWithSpriteFrameName("D2_00.png"))
        return false;

    // Sprite Properites are modified here
    setFlippedX(true);
    setScale(2.0f);

    // ---- Build animation frames ----
    Vector<SpriteFrame*> frames;
    frames.reserve(16);

    for (int i = 0; i <= 15; i++)
    {
        char name[32];
        sprintf(name, "D2_%02d.png", i);

        auto frame = SpriteFrameCache::getInstance()->getSpriteFrameByName(name);

        if (frame)
            frames.pushBack(frame);
    }

    // 🔑 CREATE AND RUN ANIMATION
    if (!frames.empty())
    {
        auto animation = Animation::createWithSpriteFrames(frames, 0.08f);
        auto animate   = Animate::create(animation);
        runAction(RepeatForever::create(animate));
    }

    // ---- Physics body ----
    auto size = getContentSize();

    auto body = PhysicsBody::createBox(Size(size.width * 0.6f, size.height * 0.6f), PhysicsMaterial(0.1f, 0.0f, 0.0f));

    body->setDynamic(false);
    body->setGravityEnable(false);
    body->setRotationEnable(false);

    body->setCategoryBitmask(ENEMY_BIT);        // ENEMY
    body->setCollisionBitmask(PROJECTILE_BIT);  // PLAYER / BULLET
    body->setContactTestBitmask(PROJECTILE_BIT);

    setPhysicsBody(body);

    scheduleUpdate();
    return true;
}

void Enemy_Drone::shoot() {};

void Enemy_Drone::onHit()
{
    if (_isDying)
        return;
    _isDying = true;
    if (auto body = getPhysicsBody())
        body->setEnabled(false);  // 🔑 stop further contacts
    removeFromParent();           // detach safely
};

void Enemy_Drone::update(float dt) {};
void Enemy_Drone::die()
{
    AudioEngine::play2d("sfx_Laser_Normal_D.wav");

    auto pos = getPosition();

   
    if (auto scene = dynamic_cast<WorldScene*>(getScene()))
    {
        scene->spawnExplosion(pos);
        scene->queueNodeForRemoval(this);  // ✅ NEW
    }
}

 
