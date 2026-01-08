#include "Projectiles.h"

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
    // Scene size
    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin      = Director::getInstance()->getVisibleOrigin();
    auto spritecache = SpriteFrameCache::getInstance();

    std::string frameName;

    switch (style)
    {
    case ProjectileStyle::NORMAL:
        frameName = "01.png";
        break;

    case ProjectileStyle::SPREAD:
        frameName = "02.png";
        break;

    case ProjectileStyle::TRIPLE:
        frameName = "03.png";
        break;

    case ProjectileStyle::DOUBLE:
        frameName = "05.png";
        break;

    case ProjectileStyle::RAPID:
        frameName = "08.png";
        break;
    }

    // Sprite Creation
    auto bullet = Sprite::createWithSpriteFrameName(frameName);
    bullet->setScale(0.5f);
    this->setContentSize(bullet->getContentSize() / 2);
    this->setAnchorPoint(Vec2::ANCHOR_MIDDLE);
    bullet->setPosition(this->getContentSize() / 2);
    auto body = PhysicsBody::createBox(this->getContentSize()/2);

    body->setCategoryBitmask(PROJECTILE_BIT);
    body->setCollisionBitmask(ENEMY_BIT);
    body->setContactTestBitmask(ENEMY_BIT);


    this->setPhysicsBody(body);

    addChild(bullet, 20);
 

    return true;
}
