#pragma once

#include "axmol.h"
 #include "Settings.h"
#include "PhysicsHelper.h"
using namespace ax;

class Coin : public Sprite
{
public:
    static Coin* create();
      bool init() override;

private:
};
