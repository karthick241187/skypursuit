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

    //// -------- Flame animation (child sprite) --------
    //Vector<SpriteFrame*> flameFrames;
    //flameFrames.reserve(3);

    //for (int i = 0; i <= 2; i++)
    //{
    //    char frameName[32];
    //    sprintf(frameName, "torpedo_flame_%d.png", i);  // torpedo_flame_1.png, torpedo_flame_2.png
    //    auto frame = spritecache->getSpriteFrameByName(frameName);
    //    if (frame)
    //        flameFrames.pushBack(frame);
    //}

    //// Create flame sprite using the first frame
    //auto flame = Sprite::createWithSpriteFrame(flameFrames.at(0));
    //flame->setAnchorPoint(Vec2(0.5f, 1.0f));
    //flame->setPosition(Vec2(getContentSize().width * 0.5f, 0.0f));
    //flame->setScale(0.5f * this->getScale());
    //addChild(flame, -1);

    //// Create and run the flame animation
    //auto flameAnim = Animation::createWithSpriteFrames(flameFrames, 0.1f);
    //flame->runAction(RepeatForever::create(Animate::create(flameAnim)));

    return true;
}
