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

    char size[100];
    sprintf(size, "size X: %f size Y: %f", origin.x, origin.y);

    const char* type[] = {"blue", "yellow", "red", "green"};
    int color          = ax::RandomHelper::random_int(0, 3);

    char planeName[50];
    int planeid = ax::RandomHelper::random_int(1, 3);
    sprintf(planeName, "plane_%d_%s.png", planeid, type[color]);

    _planeId = planeid;

    // ✅ THIS sprite becomes the plane

   if (!Sprite::initWithSpriteFrameName(planeName))
        return false;


    // -------- Flame animation (child sprite) --------
   Vector<SpriteFrame*> flameFrames;
   flameFrames.reserve(3);

     for (int i = 0; i <= 2; i++)
    {
        char frameName[32];
        sprintf(frameName, "torpedo_flame_%d.png", i);  // torpedo_flame_1.png, torpedo_flame_2.png
        auto frame = spritecache->getSpriteFrameByName(frameName);
        if (frame)
            flameFrames.pushBack(frame);
    }

    // Create flame sprite using the first frame
    auto flame = Sprite::createWithSpriteFrame(flameFrames.at(0));
    flame->setAnchorPoint(Vec2(0.75f, 0.0f));
     addChild(flame, -1);


    // Create and run the flame animation
    auto flameAnim   = Animation::createWithSpriteFrames(flameFrames, 0.1f);
     flame->runAction(RepeatForever::create(Animate::create(flameAnim)));
  
    return true;
}
