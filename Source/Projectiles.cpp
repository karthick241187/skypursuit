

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
Projectiles* Projectiles::create(ProjectileStyle style)
{
    Projectiles* plane = new (std::nothrow) Projectiles();
    if (plane && plane->initWithStyle(style))
    {
        plane->autorelease();
        return plane;
    }
    AX_SAFE_DELETE(plane);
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
            frameName = "04.png";
            break;

        case ProjectileStyle::TRIPLE:
            frameName = "02.png";
            break;

        case ProjectileStyle::DOUBLE:
            frameName = "03.png";
            break;

        case ProjectileStyle::RAPID:
            frameName = "13.png";
            break;
        }

    //Sprite Creation
    auto torpedo = Sprite::createWithSpriteFrameName(frameName);
    this->setContentSize(torpedo->getContentSize());
    addChild(torpedo, 20);

    return true;
}
