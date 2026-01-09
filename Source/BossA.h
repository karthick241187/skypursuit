#pragma once
#include "axmol.h"

// boss animation
// boss hit feedback
//  boss score update
// boss will shoot

USING_NS_AX;
// Replace the incorrect usage of CREATE_FUNC with the correct macro usage
class BossA : public Sprite
{
public:
    static BossA* create();
    bool init() override;
    void DeathAnimation();
    void shoot();
    void attack();
    void createAnimation();

public:  // variables or properties that boss needs ?
};
