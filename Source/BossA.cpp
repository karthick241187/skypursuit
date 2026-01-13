#include "BossA.h"
#include "WorldScene.h"
#include "Player_entity.h"
BossA* BossA::create()
{
    auto boss = new (std::nothrow) BossA();
    if (boss && boss->init())
    {
        boss->autorelease();
        return boss;
    }
    delete boss;
    return nullptr;
}

bool BossA::init()
{
    if (!Sprite::init())
    {
        return false;
    }

    createAnimation();

    return true;
}

void BossA::DeathAnimation() {}

void BossA::spit()
{
    if (_stopSpitting)
    {
        return;
    }
    auto scene = dynamic_cast<WorldScene*>(getParent());
    if (!scene)
        return;

    auto player = scene->_playerPlane;

    Vec2 playerPos = player->getPosition();
    Vec2 spawnPos  = getPosition();
    // Direction to player
    Vec2 dir = playerPos - spawnPos;
    dir.normalize();
    float angleRad = atan2(dir.y, dir.x);

    // float angleRad = AX_DEGREES_TO_RADIANS(180.0f);

    scene->fireEnemyBullet(spawnPos, angleRad, ProjectileStyle::BOSS);
}

void BossA::createAnimation()
{
    auto spritecache = SpriteFrameCache::getInstance();

    Vector<SpriteFrame*> frames;
    frames.reserve(6);

    for (int i = 1; i <= 6; i++)
    {
        char name[32];
        snprintf(name, sizeof(name), "Boss_%d.png", i);

        auto frame = spritecache->getSpriteFrameByName(name);
        if (frame)
            frames.pushBack(frame);
    }
    if (frames.empty())
        return;
    // 🔑 SET THE SPRITE FRAME ON *THIS* SPRITE
    setSpriteFrame(frames.at(0));
    setScale(1.50f);
    auto animation = Animation::createWithSpriteFrames(frames, 0.1f);
    auto animate   = Animate::create(animation);

    runAction(RepeatForever::create(animate));
    auto body = PhysicsBody::createBox(getContentSize() * 0.7f);

    body->setCategoryBitmask(BOSS_BIT);
    body->setCollisionBitmask(PLAYER_BIT | PROJECTILE_BIT);
    body->setContactTestBitmask(PLAYER_BIT | PROJECTILE_BIT);

    body->setDynamic(false);
    body->setGravityEnable(false);
    body->setRotationEnable(false);

    setPhysicsBody(body);
    attachHealthBar();
}

void BossA::startAttack()
{
    runAction(RepeatForever::create(
        Sequence::create(CallFunc::create(AX_CALLBACK_0(BossA::spit, this)), DelayTime::create(1.0f), nullptr)));
}

void BossA::takeDamage(float damage)
{
    if (_isDying)
        return;
    _currentHealth -= damage;
    if (_currentHealth < 0)
        _currentHealth = 0;

    // Update progress (0-100%)
    float percent = (_currentHealth / _maxHealth) * 100.0f;
    _healthBarFill->setPercentage(percent);
 

    // Hit feedback
    this->runAction(
        Sequence::create(TintTo::create(0.05f, 255, 150, 150), TintTo::create(0.1f, 255, 255, 255), nullptr));
    // AudioEngine::play2d("sfx_hit.wav");

    // === POWER-UP DROP ON HIT ===
    if (_currentHealth > 0)  // prevent double-spawn on death frame
    {
        float dropChance = 0.02f;  // small chance per hit
        if (rand_0_1() < dropChance)
        {
            if (auto scene = dynamic_cast<WorldScene*>(getScene()))
            {
                PowerUpType type = static_cast<PowerUpType>(rand() % 4);

                scene->spawnPowerUp(getPosition(), type);
            }
        }
    }

    // DEATH
    if (_currentHealth <= 0)
    {
        _isDying = true;
        // Disable physics to stop more collisions
        if (auto body = getPhysicsBody())
            body->setEnabled(false);

        // Play explosion sound
        // AudioEngine::play2d("sfx_Laser_Normal_D.wav");

        // Spawn explosion effect
        if (auto scene = dynamic_cast<WorldScene*>(getScene()))
        {
            AXLOG("bos explsion spawing");

            
        _stopSpitting = true;
            scene->spawnBossExplosion(getPosition());
            scene->onBossDefeated();

         }
        else
        {
            AXLOG("bos explsion spawing - no scene");
        }

        // DEATH ANIMATION — CORRECT WAY
        this->runAction(Sequence::create(
            Spawn::create(ScaleTo::create(0.2f, 1.6f), FadeOut::create(0.2f), nullptr),
            RemoveSelf::create(),  // ← This removes the entire drone + all children (including health bar)
            nullptr));
    }
}

void BossA::attachHealthBar()
{
    float offsetY = this->getContentSize().height + 15.0f;

    _healthBarBase = Sprite::createWithSpriteFrameName("Health_Bar_Table.png");
    _healthBarBase->setScale(1.5f);
    _healthBarBase->setPosition(Vec2(this->getContentSize().width / 2, offsetY));

    addChild(this->_healthBarBase, 10);  // High z-order  heathBar_Red.png

    // 2. Red fill (ProgressTimer wraps this sprite)
    auto fillSprite = Sprite::createWithSpriteFrameName("Health_Bar_Red.png");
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
}
