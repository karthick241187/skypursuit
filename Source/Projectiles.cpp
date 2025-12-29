

#include "Projectiles.h"

//single repsponsible principe
//opne /closed proincipe
// principle fo composition over inheritance
// liskov substitution principle
//RAII
//DRY
// YAGNI - you ar not gonna need it
// KISS



USING_NS_AX;
Projectiles* Projectiles::create()
{
    Projectiles* plane = new (std::nothrow) Projectiles();
    if (plane && plane->init())
    {
        plane->autorelease();
        return plane;
    }
    AX_SAFE_DELETE(plane);
    return nullptr;
}



bool Projectiles::init()
{
    if (!Node::init())
        return false;

    //Scene size
    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin      = Director::getInstance()->getVisibleOrigin();
    auto spritecache = SpriteFrameCache::getInstance();

    //Sprite Creation
    auto torpedo = Sprite::createWithSpriteFrameName("01.png");
    this->setContentSize(torpedo->getContentSize());
    addChild(torpedo, 0);

    return true;
}
