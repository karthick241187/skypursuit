#pragma once
#include "Plane_BaseClass.h"
class Enemy_Entity : public Plane_BaseClass
{

    public:
   static  Enemy_Entity* create();
        bool init() override; 
    int _EnemyplaneId = -1;
        void update(float delta) override;
   

private:
 
    };
