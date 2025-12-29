#pragma once

#include "axmol.h"

USING_NS_AX;

// Plane and flame creation happens here for both enemy and player plane
class Plane_BaseClass : public Sprite
{
private:
    static int _planeId;

public:
    Plane_BaseClass* create();
    virtual bool init();
};
