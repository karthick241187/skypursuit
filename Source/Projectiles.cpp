#include "Projectiles.h"

// projectile class - emits projectile for player and boss

USING_NS_AX;
Projectiles* Projectiles::create(ProjectileStyle style)
{
    Projectiles* bullet = new (std::nothrow) Projectiles();
    if (bullet && bullet->initWithStyle(style))
    {
        bullet->autorelease();
        return bullet;
    }
    AX_SAFE_DELETE(bullet);
    return nullptr;
}

bool Projectiles::initWithStyle(ProjectileStyle style)
{
    if (!Node::init())
        return false;

    auto cache = SpriteFrameCache::getInstance();

    Vector<SpriteFrame*> frames;

    switch (style)
    {
    case ProjectileStyle::NORMAL:
        frames.pushBack(cache->getSpriteFrameByName("01.png"));
        break;

    case ProjectileStyle::SPREAD:
        frames.pushBack(cache->getSpriteFrameByName("02.png"));
        break;

    case ProjectileStyle::TRIPLE:
        frames.pushBack(cache->getSpriteFrameByName("03.png"));
        break;

    case ProjectileStyle::DOUBLE:
        frames.pushBack(cache->getSpriteFrameByName("05.png"));
        break;

    case ProjectileStyle::RAPID:
        frames.pushBack(cache->getSpriteFrameByName("08.png"));
        break;

    case ProjectileStyle::BOSS:  // 🔥 ANIMATED PROJECTILE
        frames.pushBack(cache->getSpriteFrameByName("21.png"));
        frames.pushBack(cache->getSpriteFrameByName("21_2.png"));
        break;
    }

    // Safety check
    if (frames.empty())
        return false;

    // Sprite Creation

    auto bullet = Sprite::createWithSpriteFrame(frames.at(0));
    bullet->setScale(0.75f);

    // 🔑 If more than 1 frame → animate
    if (frames.size() > 1)
    {
        auto anim = Animation::createWithSpriteFrames(frames, 0.1f);
        // bullet->setFlippedY(true);

        bullet->runAction(RepeatForever::create(Animate::create(anim)));
    }

 auto trail = ParticleSystemQuad::create();
    trail->setTexture(Director::getInstance()->getTextureCache()->addImage("trace_01.png"));

    trail->setDuration(-1);
    trail->setEmissionRate(60);

    trail->setLife(0.3f);
    trail->setLifeVar(0.1f);

    trail->setSpeed(140);
    trail->setSpeedVar(40);

    trail->setAngle(270);
    trail->setAngleVar(8);

    trail->setStartSize(10);
    trail->setEndSize(0);

    trail->setStartColor(Color4F(1.0f, 0.8f, 0.2f, 1.0f));
    trail->setEndColor(Color4F(1.0f, 0.2f, 0.0f, 0.0f));

    trail->setBlendAdditive(true);

    // spawn at bullet tail
    trail->setPosition(Vec2(0, -bullet->getContentSize().height * 0.5f));

    bullet->addChild(trail);











    // Node setup
    this->setContentSize(bullet->getContentSize() / 2);
    this->setAnchorPoint(Vec2::ANCHOR_MIDDLE);
    bullet->setPosition(this->getContentSize() / 2);

    // Physics
    auto body = PhysicsBody::createBox(this->getContentSize() / 2);
    body->setDynamic(false);
    body->setGravityEnable(false);
    body->setCategoryBitmask(PROJECTILE_BIT);
    body->setCollisionBitmask(ENEMY_BIT | BOSS_BIT);
    body->setContactTestBitmask(ENEMY_BIT | BOSS_BIT);
    this->setPhysicsBody(body);

    addChild(bullet, 20);

    return true;
}
