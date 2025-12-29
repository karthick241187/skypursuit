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
    if (!Node::init())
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

    // Create Plane
    auto plane = Sprite::createWithSpriteFrameName(planeName);
 
    this->setContentSize(plane->getContentSize());
   

    addChild(plane, 0);

    // Flame Animation
    Vector<SpriteFrame*> flameFrames(3);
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
    plane->addChild(flame, -1);


    // Create and run the flame animation
    auto flameAnim   = Animation::createWithSpriteFrames(flameFrames, 0.1f);
    auto flameaction = Animate::create(flameAnim);
    flame->runAction(RepeatForever::create(flameaction));
    flameaction->retain();

    //// create the swing action
    // auto moveUp   = MoveBy::create(.3f, Vec2(0, 6));
    // auto moveDown = MoveBy::create(.2f, Vec2(0, -6));
    //_swing        = RepeatForever::create(Sequence::create(moveUp, moveDown, NULL));
    //_swing->retain();

    return true;
}
