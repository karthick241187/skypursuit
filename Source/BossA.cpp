#include "BossA.h"

 BossA* BossA::create()
{
    auto boss = new (std::nothrow) BossA();
    if (boss && boss->init())
    {
        boss->autorelease();
        return boss;
    }
    delete boss;
    return nullptr;
}

bool BossA::init()
{
    if (!Sprite::init())
    {
        return false;
    }

    createAnimation();

    return true;
}

void BossA::DeathAnimation() {}

void BossA::attack() {}

void BossA::createAnimation()
{
    auto spritecache = SpriteFrameCache::getInstance();

    Vector<SpriteFrame*> frames;
    frames.reserve(6);

    for (int i = 1; i <= 6; i++)
    {
        char name[32];
        snprintf(name, sizeof(name), "Boss_%d.png", i);

        auto frame = spritecache->getSpriteFrameByName(name);
        if (frame)
            frames.pushBack(frame);
    }
    if (frames.empty())
        return;
    // 🔑 SET THE SPRITE FRAME ON *THIS* SPRITE
    setSpriteFrame(frames.at(0));

    auto animation = Animation::createWithSpriteFrames(frames, 0.1f);
    auto animate   = Animate::create(animation);

    runAction(RepeatForever::create(animate));
}
