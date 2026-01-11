#include "Plane_BaseClass.h"

int Plane_BaseClass::_planeId = -1;
Plane_BaseClass* Plane_BaseClass::create()
{
    Plane_BaseClass* plane = new (std::nothrow) Plane_BaseClass();
    if (plane && plane->init())
    {
        plane->autorelease();
        return plane;
    }
    AX_SAFE_DELETE(plane);
    return nullptr;
}

bool Plane_BaseClass::init()
{
    if (!Sprite::init())
        return false;

    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin      = Director::getInstance()->getVisibleOrigin();
    auto spritecache = SpriteFrameCache::getInstance();

    char letter = 'A' + ax::RandomHelper::random_int(0, 4);
    char shipName[64];
    sprintf(shipName, "Ship_2_%c_Small_NoLight.png", letter);

    // ✅ THIS sprite becomes the plane

    if (!Sprite::initWithSpriteFrameName(shipName))
    {
        AXLOG("Failed to load ship frame: %s", shipName);
        return false;
    }


    return true;
}
