#include "Player_entity.h"
Player_entity* Player_entity::create()
{
    Player_entity* player = new (std::nothrow) Player_entity();
    if (player && player->init())  // calls Player_entity::init
    {
        player->autorelease();
        return player;
    }
    AX_SAFE_DELETE(player);
    return nullptr;
}
bool Player_entity::init()
{
    // Call base class init first
    if (!Plane_BaseClass::init())  // <-- important
    return false;
    this->getContentSize();
    
    // Now do player-specific setup
    // For example, create idle/fly actions, physics, etc.
    // _swing = ...
    // _idle = ...
    // create the swing action
    auto moveUp   = MoveBy::create(.3f, Vec2(0, 6));
    auto moveDown = MoveBy::create(.2f, Vec2(0, -6));
    _swing        = RepeatForever::create(Sequence::create(moveUp, moveDown, NULL));
    _swing->retain();
    return true;
}


void Player_entity::idle() {

    runAction(_swing);

}

void Player_entity::stop() {}
void Player_entity::fly() {}
