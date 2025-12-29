#include "Enemy_Entity.h"
Enemy_Entity* Enemy_Entity::create()
{
    Enemy_Entity* Enemy = new (std::nothrow) Enemy_Entity();
    if (Enemy && Enemy->init())  // calls Player_entity::init
    {
        Enemy->autorelease();
        return Enemy;
    }
    AX_SAFE_DELETE(Enemy);
    return nullptr;
}

bool Enemy_Entity::init()
{
    // Call base class init first
    if (!Plane_BaseClass::init())  // <-- important
    
        return false;
    scheduleUpdate();
    return true;

}




void Enemy_Entity::update(float delta)

{




}
