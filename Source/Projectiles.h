#pragma once

#include "axmol.h"

#include "GameEnums.h"
#include "Settings.h"

USING_NS_AX;

class Projectiles : public Sprite
{
public:
    static Projectiles* create(ProjectileStyle style);

    bool initWithStyle(ProjectileStyle style);

    void addTrail(Vec2 pos);
};
