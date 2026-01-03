#pragma once

#include "axmol.h"

#include "GameEnums.h"

USING_NS_AX;

class Projectiles : public Sprite
{
public:

 static Projectiles* create(ProjectileStyle style);

    bool initWithStyle(ProjectileStyle style);

};

