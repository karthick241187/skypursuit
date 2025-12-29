#include "Coin.h"

bool Coin::init()
{
    if (!Node::init())
        return false;
 
    auto spritecache = SpriteFrameCache::getInstance();

    // Flame Animation
    Vector<SpriteFrame*> coinFrames;
    for (int i = 0; i <= 14; i++)
    {
        char frameName[64] = {0};
        sprintf(frameName, "__bronze_coin_fly_up_down_movement_%03d.png",
                i);  // Example: bronze_coin_fly_001.png, _002.png, etc.
        auto frame = spritecache->getSpriteFrameByName(frameName);
        if (frame)
            coinFrames.pushBack(frame);
        else
            AXLOG("Warning: Missing frame %s", frameName);  // Debug help
    }
    if (coinFrames.empty())
        return false;  // No frames loaded

    // Create the coin sprite with the first frame
  
    auto coinSprite = Sprite::createWithSpriteFrame(coinFrames.front());

    addChild(coinSprite, 50);
    this->setContentSize(coinSprite->getContentSize());
    // Create and run the flying animation
    auto animation = Animation::createWithSpriteFrames(coinFrames, 0.1f);
    auto animate   = Animate::create(animation);
    coinSprite->runAction(RepeatForever::create(animate));  // Set content size based on the sprite

    return true;
}
Coin* Coin::create()
{
    Coin* coin = new (std::nothrow) Coin();
    if (coin && coin->init())  // calls Coin::init
    {
        coin->autorelease();

        return coin;
    }
    AX_SAFE_DELETE(coin);
    return nullptr;
}
