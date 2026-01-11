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

    //this->setScale(0.9f);
    //this->getContentSize();
    //auto shield = ax::ParticleGalaxy::create();
    //shield->setTotalParticles(100);
    //shield->setPosition(this->getPosition());
    //shield->setScale(1.2f);
    //this->addChild(shield);
     //auto  size = this->getContentSize();
  //// In ship init():
  //   ParticleFire* _thruster = ax::ParticleFire::create();
  //   _thruster->setTotalParticles(150);
  //   _thruster->setStartSize(20);
  //   _thruster->setEndSize(40);                            // Flare out
  //   _thruster->setLife(0.8f);                             // Short bursts
  //   _thruster->setPosition(Vec2(0, -size.height / 2.0f));  // Nozzle pos
  //   _thruster->setScale(1.5f);
  //   this->addChild(
  //       _thruster);  // Relative to ship
  //                             // In update(): thruster->setActive(thrusting);  // Toggle on accelerate
  //                             //    // Pulse: shield->setScale(sin(Director::getInstance()->getTotalTime()) * 0.1f + 1.0f);

    auto size = this->getContentSize();

    auto thruster = ParticleSystemQuad::create();
    thruster->setTexture(Director::getInstance()->getTextureCache()->addImage("muzzle_03.png"));

    thruster->setScaleY(-1);  // invert Y axis to make particles go downwards (since default angle is 90 degrees)

    thruster->setDuration(-1);  // infinite
    thruster->setEmissionRate(80);
    thruster->setLife(0.4f);
    thruster->setLifeVar(0.1f);

    thruster->setAngle(270);
    thruster->setAngleVar(10);

    thruster->setStartSize(50.0f);
    thruster->setEndSize(5.0f);

    thruster->setStartColor(Color4F::BLUE);
    thruster->setEndColor(Color4F::ORANGE);

    thruster->setPosition(size.width/2, 0.0f);
    this->addChild(thruster);



    auto moveUp   = MoveBy::create(.3f, Vec2(0, 6));
    auto moveDown = MoveBy::create(.2f, Vec2(0, -6));
    _swing        = RepeatForever::create(Sequence::create(moveUp, moveDown, NULL));
    _swing->retain();
    return true;
}

void Player_entity::idle()
{
    runAction(_swing);
}

void Player_entity::stop() {}
void Player_entity::fly() {}

