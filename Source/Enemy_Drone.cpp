#include "Enemy_Drone.h"
#include "WorldScene.h"

Enemy_Drone* Enemy_Drone::create()
{
    Enemy_Drone* drone = new (std::nothrow) Enemy_Drone();
    if (drone && drone->init())  // calls Player_entity::init
    {
        drone->autorelease();
        return drone;
    }
    AX_SAFE_DELETE(drone);
    return nullptr;
};

bool Enemy_Drone::init()
{
    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin      = Director::getInstance()->getVisibleOrigin();
    auto spritecache = SpriteFrameCache::getInstance();

    char letter = 'A' + ax::RandomHelper::random_int(0, 4);
    char shipName[64];
    sprintf(shipName, "Ship_1_%c_Small.png", letter);
 

    if (!Sprite::initWithSpriteFrameName(shipName))
    {
        AXLOG("Failed to load ship frame: %s", shipName);
        return false;
    } 
 
   
   // setFlippedX(true);
    this->setScale(0.5f);

    // ---- Build animation frames ----
    Vector<SpriteFrame*> frames;
 
    // ---- Physics body ----
    auto size = getContentSize();

    auto body = PhysicsBody::createBox(Size(size.width * 0.6f, size.height * 0.6f), PhysicsMaterial(0.1f, 0.0f, 0.0f));

    body->setDynamic(false);
    body->setGravityEnable(false);
    body->setRotationEnable(false);

    body->setCategoryBitmask(ENEMY_BIT);        // ENEMY
    body->setCollisionBitmask(PROJECTILE_BIT);  // PLAYER / BULLET
    body->setContactTestBitmask(PROJECTILE_BIT);

    setPhysicsBody(body);

    // create healkthbar

    float offsetY = this->getContentSize().height * 0.6f;

    _healthBarBase = Sprite::createWithSpriteFrameName("heathBar_Red.png");
    _healthBarBase->setScale(0.3f);
    _healthBarBase->setPosition(Vec2(0, offsetY));

    addChild(this->_healthBarBase, 10);  // High z-order  heathBar_Red.png

    // 2. Red fill (ProgressTimer wraps this sprite)
    auto fillSprite = Sprite::createWithSpriteFrameName("heathBar_Base.png");
    fillSprite->setAnchorPoint(Vec2(0, 0.5f));  // Important for left-aligned fill
    // Create ProgressTimer using the fill sprite
    _healthBarFill = ProgressTimer::create(fillSprite);
    _healthBarFill->setType(ProgressTimer::Type::BAR);
    _healthBarFill->setMidpoint(Vec2(0, 0.5f));    // Start from left
    _healthBarFill->setBarChangeRate(Vec2(1, 0));  // Change horizontally
    _healthBarFill->setPercentage(100.0f);
    _healthBarFill->setPosition(_healthBarBase->getContentSize() / 2);

    // Add ONLY the ProgressTimer to the base (not the raw sprite)
    _healthBarBase->addChild(_healthBarFill, 11);

    scheduleUpdate();
    return true;
}

void Enemy_Drone::shoot() {};

void Enemy_Drone::onHit() {
    //// Optional: flash white on hit
    // this->runAction(TintTo::create(0.05f, 255, 100, 100));
    // this->runAction(TintTo::create(0.1f, 255, 255, 255));  // back to normal

    //// Play hit sound
    // AudioEngine::play2d("sfx_Laser_Hit.wav");
};

void Enemy_Drone::update(float dt) {};

void Enemy_Drone::takeDamage(float damage)
{
    if (_isDying)
        return;  // Already dying — ignore extra hits
    _currentHealth -= damage;
    if (_currentHealth < 0)
        _currentHealth = 0;

    // Update progress (0-100%)
    float percent = (_currentHealth / _maxHealth) * 100.0f;
    _healthBarFill->setPercentage(percent);

    // Optional: Tint fill for damage levels (green → yellow → red)
    Color3B color = Color3B::GREEN;
    if (percent < 60)
        color = Color3B::YELLOW;
    if (percent < 30)
        color = Color3B::RED;
    _healthBarFill->setColor(color);

    // Hit feedback
    this->runAction(
        Sequence::create(TintTo::create(0.05f, 255, 150, 150), TintTo::create(0.1f, 255, 255, 255), nullptr));
    AudioEngine::play2d("sfx_hit.wav");

    // DEATH
    if (_currentHealth <= 0)
    {
        _isDying = true;

        // Disable physics to stop more collisions
        if (auto body = getPhysicsBody())
            body->setEnabled(false);

            // 🔑 REPORT DEATH EXACTLY ONCE
        if (!_reportedDeath && formationManager)
        {
            _reportedDeath = true;
            formationManager->onEnemyDestroyed(waveId);
        }

        // Play explosion sound
        AudioEngine::play2d("sfx_Laser_Normal_D.wav");

        // Spawn explosion effect
        if (auto scene = dynamic_cast<WorldScene*>(getScene()))
        {
            scene->spawnExplosion(getPosition());
            // === POWER-UP DROP (10% chance) ===
            float dropChance = 0.25f;  // 20% chance — adjust as needed!
            if (rand_0_1() < dropChance)
            {
                // Random power-up type
                int randomType   = rand() % 4;  // 0-3
                PowerUpType type = static_cast<PowerUpType>(randomType);

                scene->spawnPowerUp(getPosition(), type);
            }
        }
        if (formationManager)
        {
          //  AXLOG("Enemy_Drone died, reporting to FormationManager (waveId=%d)", waveId);

            formationManager->onEnemyDestroyed(waveId);
        }
        else
        {
            AXLOG("ERROR: formationManager is NULL");
        }
        // DEATH ANIMATION — CORRECT WAY
        this->runAction(Sequence::create(
            Spawn::create(ScaleTo::create(0.2f, 1.6f), FadeOut::create(0.2f), nullptr),
            RemoveSelf::create(),  // ← This removes the entire drone + all children (including health bar)
            nullptr));
    }
}
