#include "WorldScene.h"
#include "ui/CocosGUI.h"
#include "GameOver.h"
#include "PhysicsHelper.h"
#include "Shake.h"
#include "audio/AudioEngine.h"
#include <cmath>

USING_NS_AX;

using namespace ax::ui;

Scene* WorldScene::create()
{
    auto scene = new (std::nothrow) WorldScene();
    if (scene && scene->init())
    {
        scene->autorelease();
        return scene;
    }
    AX_SAFE_DELETE(scene);
    return nullptr;
}

bool WorldScene::init()
{
    AXLOG("World Scene initialized");

    if (!Scene::initWithPhysics())
        return false;

    getPhysicsWorld()->setGravity(Vec2(0, -900));
    getPhysicsWorld()->setDebugDrawMask(0xffff);

    _visibleSize = Director::getInstance()->getVisibleSize();
    //  auto spritecache = SpriteFrameCache::getInstance();

    // Physics contact listener
    auto contactListener            = EventListenerPhysicsContact::create();
    contactListener->onContactBegin = AX_CALLBACK_1(WorldScene::onPhysicsContactBegin, this);
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(contactListener, this);

    _musicGamePlayID = AudioEngine::play2d("police_theme_loopable.mp3", true, 0.3f);

    Vec2 origin = Director::getInstance()->getVisibleOrigin();

    // Background
    auto sky = Sprite::createWithSpriteFrameName("sky_color_top.png");
    sky->setAnchorPoint(Vec2(0.5f, 0));
    sky->setPosition(Vec2(_visibleSize.width / 2 + origin.x, origin.y));
    float scaleX = _visibleSize.width / sky->getContentSize().width;
    float scaleY = _visibleSize.height / sky->getContentSize().height;
    sky->setScale(scaleX, scaleY);
    addChild(sky, -1);

    auto createScrollLayer_func = [&](const std::string& image, float speed, int z) {
        _scrollLayer layer;
        layer.s1 = Sprite::createWithSpriteFrameName(image);
        layer.s2 = Sprite::createWithSpriteFrameName(image);
        layer.s1->setAnchorPoint(Vec2::ZERO);
        layer.s2->setAnchorPoint(Vec2::ZERO);
        layer.s1->setPosition(Vec2(0, origin.y));
        layer.s2->setPosition(Vec2(_visibleSize.width, origin.y));
        layer.speed = speed;
        addChild(layer.s1, z);
        addChild(layer.s2, z);
        return layer;
    };

    _cloud        = createScrollLayer_func("mid_ground_cloud_1.png", 50.0f, 0);
    _farMountain  = createScrollLayer_func("farground_mountains.png", 90.0f, 1);
    _midMountain  = createScrollLayer_func("midground_mountains.png", 150.0f, 2);
    _foreMountain = createScrollLayer_func("foreground_mountains.png", 200.0f, 3);

    // "Press Enter" label
    _EnterLabel = Label::createWithTTF("Press Enter / Touch to Start", "fonts/Darling Coffee.ttf", 48);
    _EnterLabel->setPosition(Vec2(_visibleSize.width * 0.5, _visibleSize.height * 0.5));
    addChild(_EnterLabel, 10);
  

    addPlayer();
    addUi();
    // Create and add the Score node
    _scoreNode = Score::create();
    if (_scoreNode)
    {
        addChild(_scoreNode, 10);  // High z-order
    }

    _blastAnim = createBlastAnimation();
    _blastAnim->retain();

    scheduleUpdate();

    _state = GameState::INIT;

    // Keyboard listener
    _keyboardListener                = EventListenerKeyboard::create();
    _keyboardListener->onKeyPressed  = AX_CALLBACK_2(WorldScene::onKeyPress, this);
    _keyboardListener->onKeyReleased = AX_CALLBACK_2(WorldScene::onKeyRelease, this);
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(_keyboardListener, this);

    // Touch listener
    _touchListener = EventListenerTouchAllAtOnce::create();
   // _touchOneByOneListenr->setSwallowTouches(true);
    _touchListener->onTouchesBegan = AX_CALLBACK_2(WorldScene::onTouchBegan, this);

    _touchListener->onTouchesMoved = AX_CALLBACK_2(WorldScene::onTouchMoved, this);

    _touchListener->onTouchesEnded = AX_CALLBACK_2(WorldScene::onTouchEnded, this);

    _touchListener->onTouchesCancelled = AX_CALLBACK_2(WorldScene::onTouchEnded, this);

    getEventDispatcher()->addEventListenerWithSceneGraphPriority(_touchListener, this);
    return true;
}
//===================== Physics Contact =======================
bool WorldScene::onPhysicsContactBegin(const PhysicsContact& contact)
{
    auto bodyA = contact.getShapeA()->getBody();
    auto bodyB = contact.getShapeB()->getBody();
    if (!bodyA || !bodyB)
        return true;
    if (!bodyA->getNode() || !bodyB->getNode())
        return true;

    // Projectile vs Enemy
    bool isProjectileCollision =
        (bodyA->getCategoryBitmask() & PROJECTILE_BIT && bodyB->getCategoryBitmask() & ENEMY_BIT) ||
        (bodyA->getCategoryBitmask() & ENEMY_BIT && bodyB->getCategoryBitmask() & PROJECTILE_BIT);

    if (isProjectileCollision)  // Projectile vs Enemy
    {
        PhysicsBody* enemyBody      = (bodyA->getCategoryBitmask() & ENEMY_BIT) ? bodyA : bodyB;
        PhysicsBody* projectileBody = (bodyA->getCategoryBitmask() & PROJECTILE_BIT) ? bodyA : bodyB;

        auto enemyNode = enemyBody->getNode();
        if (enemyNode)
        {
            for (int i = 0; i < _maxEnemyCap; i++)
            {
                if (_enemyPlane[i] && _enemyPlane[i] == enemyNode)
                {
                    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
                    auto pos  = _enemyPlane[i]->getPosition();
                    auto pos2 = enemyNode->getPosition();
                    _enemyPlane[i]->removeFromParent();
                    _enemyPlane[i] = nullptr;
                    spawnExplosion(pos);
                    AXLOG("EnemyPos = (%f, %f)", pos.x, pos.y);
                    // spawnSpillingCoins(pos);

                    break;
                }
            }
        }

        if (projectileBody->getNode())
            projectileBody->getNode()->removeFromParent();

        return false;
    }

    // Player vs Coin
    bool isPlayerCoinCollision = (bodyA->getCategoryBitmask() & PLAYER_BIT && bodyB->getCategoryBitmask() & COIN_BIT) ||
                                 (bodyA->getCategoryBitmask() & COIN_BIT && bodyB->getCategoryBitmask() & PLAYER_BIT);

    if (isPlayerCoinCollision)
    {
        PhysicsBody* coinBody = (bodyA->getCategoryBitmask() & COIN_BIT) ? bodyA : bodyB;
        auto coinNode         = coinBody->getNode();
        if (coinNode)
        {
            // Coin collect SFX (add your file, or use explosion/etc.)
            AudioEngine::play2d("sfx_Coin_Collect.wav");  // Replace with your coin sound

            Vec2 pos = coinNode->getPosition();
            coinNode->removeFromParent();

            //  AXLOG("EnemyPos", pos);
            // Score on COLLECTION (tune value)

            _scoreNode->addScore(SCORE_INCREMENT);
            //   showScorePopup(pos, SCORE_INCREMENT);  // Flying score popup!
            // spawnSpillingCoins(pos);
        }

        return false;
    }

    // Player vs Enemy
    bool isPlayerEnemyCollision =
        (bodyA->getCategoryBitmask() & PLAYER_BIT && bodyB->getCategoryBitmask() & ENEMY_BIT) ||
        (bodyA->getCategoryBitmask() & ENEMY_BIT && bodyB->getCategoryBitmask() & PLAYER_BIT);
    if (isPlayerEnemyCollision)
    {
        if (_state == GameState::OVER)
            return false;

        AudioEngine::play2d("sfx_explosion.wav");
        spawnExplosion(_playerPlane->getPosition());
        //  doShake();  // If you have this from earlier code

        // Disable player physics ONCE (removed duplicate)
        if (_playerPlane && _playerPlane->getPhysicsBody())
        {
            _playerPlane->getPhysicsBody()->setEnabled(false);
            _playerPlane->getPhysicsBody()->setVelocity(Vec2::ZERO);
        }

        _state = GameState::OVER;

        // Hide HUD score
        if (_scoreNode)
            _scoreNode->setVisible(false);

        // Stop game systems
        unscheduleUpdate();  // Stops main update loop

        // Disable ALL enemies (FIX: use _maxEnemyCap, not _maxEnemies)
        for (int i = 0; i < _maxEnemyCap; i++)  // ← FIXED LOOP LIMIT
        {
            if (_enemyPlane[i] && _enemyPlane[i]->getPhysicsBody())
                _enemyPlane[i]->getPhysicsBody()->setEnabled(false);
        }

        // Show Game Over UI (this is the ONLY call - runs once)
        showGameOverUI();
        // FIXED: Properly stop game music
        if (_musicGamePlayID != -1)
        {
            AudioEngine::stop(_musicGamePlayID);
            _musicGamePlayID = -1;
        }
        // Optional: Remove listeners AFTER UI (prevents interference)
        getEventDispatcher()->removeEventListenersForTarget(this);

        // Delay player removal for dramatic effect (runs after 1s)
        runAction(Sequence::create(DelayTime::create(1.0f), CallFunc::create([this]() {
            if (_playerPlane)
            {
                _playerPlane->removeFromParent();
                _playerPlane = nullptr;
            }
        }),
                                   nullptr));

        return false;
    }
    // if (isPlayerEnemyCollision)
    //{
    //     if (_state == GameState::OVER)
    //         return false;
    //     AudioEngine::play2d("sfx_explosion.wav");
    //     spawnExplosion(_playerPlane->getPosition());

    //    if (_playerPlane && _playerPlane->getPhysicsBody())
    //    {
    //        _playerPlane->getPhysicsBody()->setEnabled(false);
    //        _playerPlane->getPhysicsBody()->setVelocity(Vec2::ZERO);
    //    }

    //    // Hide the HUD score (current + best) when game over
    //    if (_scoreNode)
    //    {
    //        _scoreNode->setVisible(false);
    //
    //    }
    //    // Optional: stop physics
    //    this->unscheduleUpdate();
    //    getEventDispatcher()->removeEventListenersForTarget(this);

    //    // Disable player and enemies
    //    if (_playerPlane && _playerPlane->getPhysicsBody())
    //        _playerPlane->getPhysicsBody()->setEnabled(false);

    //    // Freeze enemies
    //    for (int i = 0; i < _maxEnemies; i++)
    //    {
    //        /*if (_enemyPlane[i] && _enemyPlane[i]->getPhysicsBody())
    //            _enemyPlane[i]->getPhysicsBody()->setVelocity(Vec2::ZERO);*/
    //        if (_enemyPlane[i] && _enemyPlane[i]->getPhysicsBody())
    //            _enemyPlane[i]->getPhysicsBody()->setEnabled(false);
    //    }

    //    this->unschedule(AX_SCHEDULE_SELECTOR(WorldScene::spawnCoin));
    //    showGameOverUI();

    //    this->runAction(Sequence::create(DelayTime::create(1.0f), CallFunc::create([this]() {
    //        if (_playerPlane)
    //        {
    //            _playerPlane->removeFromParent();
    //            _playerPlane = nullptr;
    //        }
    //    }),
    //                                     nullptr));
    //    return false;
    //}

    return true;
}

//===================== Update =======================
void WorldScene::update(float dt)
{
    // Handle paused state
    if (_state == GameState::PAUSE)
    {
        return;  // Skip all update logic while paused
    }

    if (_state == GameState::OVER || _state == GameState::RESTARTING)
    {
        AXLOG("Game is pausd  or over or restarting, skipping update");
        return;
    }
    // Difficulty
    _difficultyTimer += dt;
    if (_difficultyTimer >= 5.0f)
    {
        _difficultyTimer = 0.0f;
        _difficultyLevel++;
        _enemySpeedMultiplier = 1.0f + _difficultyLevel * 0.25f;
        for (int i = 0; i < _maxEnemyCap; i++)
        {
            if (_enemyPlane[i])
                _enemyPlane[i]->getPhysicsBody()->setVelocity(Vec2(-ENEMY_MOVE_SPEED * _enemySpeedMultiplier, 0));
        }
    }

    if (_difficultyLevel % 2 == 0 && _difficultyLevel != _lastDifficultyIncreased && _maxEnemies < _maxEnemyCap)
    {
        _lastDifficultyIncreased = _difficultyLevel;
        _maxEnemies++;
        // addEnemies();
    }

    // Fire cooldown
    if (_fireTimer > 0.0f)
        _fireTimer -= dt;

    // Remove off-screen projectiles

    for (int i = (int)_torpedos.size() - 1; i >= 0; --i)
    {
        auto torpedo = _torpedos.at(i);
        if (!torpedo || !torpedo->getParent())
        {
            _torpedos.erase(i);
            continue;
        }
        Vec2 pos = torpedo->getPosition();
        if (pos.x > _visibleSize.width + torpedo->getContentSize().width)
        {
            torpedo->removeFromParent();
            _torpedos.erase(i);
        }
    }

    // Parallax
    float speedFactor = 0.0f;
    if (_playerPlane)
        speedFactor = clampf(_playerPlane->getPhysicsBody()->getVelocity().length() / 800.0f, 0.0f, 1.0f);

    _cloud.speed        = 50 + speedFactor * 40;
    _farMountain.speed  = 100 + speedFactor * 80;
    _midMountain.speed  = 180 + speedFactor * 150;
    _foreMountain.speed = 300 + speedFactor * 200;

    updateLayer(_cloud, dt);
    updateLayer(_farMountain, dt);
    updateLayer(_midMountain, dt);
    updateLayer(_foreMountain, dt);

    // 1. Recycle existing enemies that flew off-screen
    if (_state == GameState::RUNNING)
    {
        int activeEnemyCount        = 0;
        const float FIXED_SPAWN_GAP = 200.0f;

        for (int i = 0; i < _maxEnemyCap; i++)
        {
            if (!_enemyPlane[i])
                continue;  // Skip empty slots

            activeEnemyCount++;  // Count this as an active enemy

            auto enemy = _enemyPlane[i];
            if (enemy->getPositionX() < -enemy->getContentSize().width - 30)
            {
                float rightmostX = getRightmostEnemyX();
                float newX       = std::max(_visibleSize.width + 100.0f, rightmostX + FIXED_SPAWN_GAP);
                float newY       = getRandomPlaneYpos();
                enemy->setPosition(Vec2(newX, newY));
                enemy->getPhysicsBody()->setVelocity(Vec2(-ENEMY_MOVE_SPEED * _enemySpeedMultiplier, 0));
            }
        }

        // 2. Replace enemies that were destroyed (shot)
        if (activeEnemyCount < _maxEnemies)
        {
            spawnEnemyAtRandomY();
        }
    }

    // Player movement
    if (_state == GameState::RUNNING && _playerPlane)
    {
        Vec2 pos = _playerPlane->getPosition();
        // Move player based on joystick direction
        pos += _joystickDir * _planeMoveSpeed * dt;

        float keySpeed = 200.0f * dt;
        if (keyUp)
            pos.y += keySpeed;
        if (keyDown)
            pos.y -= keySpeed;
        if (keyLeft)
            pos.x -= keySpeed;
        if (keyRight)
            pos.x += keySpeed;

        pos.x = clampf(pos.x, 80, _visibleSize.width - 80);
        pos.y = clampf(pos.y, 80, _visibleSize.height - 80);
        _playerPlane->setPosition(pos);
    }

    if (keyEscape)
        Director::getInstance()->end();

    // Power-up
    if (_fireMode == FireMode::SPREAD)
    {
        _powerUpTimer -= dt;
        if (_powerUpTimer <= 0.0f)
            _fireMode = FireMode::NORMAL;
    }
}
bool WorldScene::onTouchBegan(const std::vector<Touch*>& touches,  Event* event)
{
    

    if ((_state == GameState::RESTARTING || _state == GameState::OVER) && !_gameOverLabel)
        return true;

    // if (_state == GameState::OVER)
    //{
    //  //   restartGame();
    //     return true;
    // }

    if (_state == GameState::INIT && _playerPlane)
    {
 
        _state = GameState::RUNNING;

        if (_playerPlane)
        {
            AXLOG("Enabling player physics body");
            _playerPlane->getPhysicsBody()->setEnabled(true);
        }

        if (_EnterLabel)
            _EnterLabel->setVisible(false);

        addEnemies();
    }

    if (_state != GameState::RUNNING || !_playerPlane)
        return false;

  for (auto touch : touches)
    {
        int id   = touch->getID();
        Vec2 pos = touch->getLocation();

        _activeTouches[id] = pos;

        if (pos.x < _visibleSize.width / 2)
        {
            // Left side: joystick
            _joystick->setPosition(pos);
            _joystickDir = Vec2::ZERO;
        }
        else
        {
            // Right side: fire
            fireProjectiles();  // or fireBulletRain if needed
        }
    }
 

  /*  if (_fireMode == FireMode::SPREAD)
        fireBulletRain(5, 60.0f);
    else
        fireProjectiles();*/

    return true;
}
void WorldScene::addUi()
{
    _uiLayer = Layer::create();
    this->addChild(_uiLayer);

    auto pauseButton = Button::create();
    pauseButton->loadTextures("pause.png", "pause.png", "", ui::Widget::TextureResType::PLIST);
    pauseButton->setPosition(Vec2(_visibleSize.width * 0.1f, _visibleSize.height * 0.9f));
    pauseButton->setScale(0.5f);
    _uiLayer->addChild(pauseButton);

    pauseButton->addClickEventListener([this](Object* sender) {
        if (_state == GameState::RUNNING)
        {
            _state = GameState::PAUSE;
            // Store current enemy speed before pausing
            _storedEnemySpeed = ENEMY_MOVE_SPEED * _enemySpeedMultiplier;

            getPhysicsWorld()->setSpeed(0.0f);  // Freeze physics

            auto pauseOverlay = LayerColor::create(Color4B(0, 0, 0, 128));
            auto resumeLabel  = Label::createWithTTF("Game Paused\nTap to Resume", "fonts/Darling Coffee.ttf", 36);
            resumeLabel->setPosition(_visibleSize / 2);
            pauseOverlay->addChild(resumeLabel);
            pauseOverlay->setTag(999);  // for easy removal later
            this->addChild(pauseOverlay, 100);

            auto touchListener = EventListenerTouchOneByOne::create();
            touchListener->setSwallowTouches(true);
            touchListener->onTouchBegan = [this, pauseOverlay](Touch* touch, Event* event) {
                _state = GameState::RUNNING;
                getPhysicsWorld()->setSpeed(1.0f);

                // === RESTORE VELOCITIES FOR ALL ENEMIES ===
                for (int i = 0; i < _maxEnemyCap; i++)
                {
                    if (_enemyPlane[i] && _enemyPlane[i]->getPhysicsBody())
                    {
                        _enemyPlane[i]->getPhysicsBody()->setVelocity(Vec2(-_storedEnemySpeed, 0));
                    }
                }
                // Restart coin spawning

                pauseOverlay->removeFromParent();
                return true;
            };
            _eventDispatcher->addEventListenerWithSceneGraphPriority(touchListener, pauseOverlay);
        }
    });

    _joystick = Layer::create();

    addChild(_joystick, 10);
    _joystick->setPosition(_visibleSize.width * 0.3, _visibleSize.height * 0.3);

    auto joystick_base = Sprite::createWithSpriteFrameName("Joystick.png");
    joystick_base->setScale(0.35f);
    auto joystick_stick = Sprite::createWithSpriteFrameName("LargeHandleFilledGrey.png");
    joystick_stick->setScale(0.35f);
    joystick_stick->setName("stick");

    _joystick->addChild(joystick_base);
    _joystick->addChild(joystick_stick);

    _joystick->setContentSize(joystick_base->getContentSize());
}

//===================== Additional Functions =======================
int WorldScene::getRandomPlaneYpos()
{
    return ax::RandomHelper::random_real(_visibleSize.height * 0.1f, _visibleSize.height * 0.8f);
}

float WorldScene::getRightmostEnemyX() const
{
    float rightmostX = 0;
    for (int i = 0; i < _maxEnemyCap; i++)  // ← Change _maxEnemies to _maxEnemyCap
    {
        if (_enemyPlane[i])
            rightmostX = std::max(rightmostX, _enemyPlane[i]->getPositionX());
    }
    return rightmostX;
}

void WorldScene::fireProjectiles()
{
    if (!_playerPlane)
        return;
    auto torpedo = Projectiles::create();
    torpedo->setScale(0.5f);
    Size s = torpedo->getContentSize();
    s.width *= 0.2f;
    s.height *= 0.3f;  // Adjust for the offset in the sprite
    auto shape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2(-60, -60));
    torpedo->setPhysicsBody(createBody(shape, false, false, PROJECTILE_BIT, ENEMY_BIT | GROUND_BIT, ENEMY_BIT));
    torpedo->setPosition(_playerPlane->getPosition());
    torpedo->getPhysicsBody()->setVelocity(Vec2(PROJECTILE_SPEED, 0));

    addChild(torpedo, 10);
    _torpedos.pushBack(torpedo);
    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}

void WorldScene::fireBulletRain(int bulletCount, float spreadAngle)
{
    Vec2 playerPos   = _playerPlane->getPosition();
    float startAngle = -spreadAngle / 2.0f;
    float angleStep  = spreadAngle / (bulletCount - 1);
    for (int i = 0; i < bulletCount; i++)
    {
        float angleRad = AX_DEGREES_TO_RADIANS(startAngle + i * angleStep);
        auto bullet    = Projectiles::create();
        bullet->setPosition(playerPos);
        bullet->setScale(0.5f);
        Size s = bullet->getContentSize();
        s.width *= 0.2f;
        s.height *= 0.3f;
        auto shape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2(-60, -60));
        bullet->setPhysicsBody(createBody(shape, false, false, PROJECTILE_BIT, ENEMY_BIT | GROUND_BIT, ENEMY_BIT));
        bullet->getPhysicsBody()->setVelocity(Vec2(cos(angleRad) * PROJECTILE_SPEED, sin(angleRad) * PROJECTILE_SPEED));
        bullet->getPhysicsBody()->setTag(PROJECTILE_TAG);
        addChild(bullet, 10);
        _torpedos.pushBack(bullet);
    }
    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}

void WorldScene::spawnExplosion(const Vec2& pos)
{
    auto sprite = Sprite::createWithSpriteFrameName("explosion_01.png");
    sprite->setPosition(pos);
    addChild(sprite, 10);
    auto animate = Animate::create(_blastAnim);
    sprite->runAction(Sequence::create(animate, RemoveSelf::create(), nullptr));
    showScorePopup(pos, SCORE_INCREMENT);
}

void WorldScene::activateSpreadPowerUp()
{
    _fireMode = FireMode::SPREAD;

    _powerUpTimer = 8.0f;

    auto flash  = TintTo::create(0.1f, 255, 255, 200);
    auto normal = TintTo::create(0.2f, 255, 255, 255);
    _playerPlane->runAction(Sequence::create(flash, normal, nullptr));

    // Screen tint
    auto overlay = LayerColor::create(Color4B(100, 255, 255, 100));
    addChild(overlay, 50);
    overlay->runAction(Sequence::create(FadeOut::create(0.5f), RemoveSelf::create(), nullptr));

    AXLOG("SPREAD POWER-UP ACTIVATED");
}

void WorldScene::doShake()
{
    stopAllActions();
    //  _gameNode->runAction(Shake::create(0.2f, Vec2(3, 3)));
}

void WorldScene::showGameOverUI()
{
    AXLOG("Showing Game Over UI");

    int finalScore = _scoreNode->getScore();
    int topScore   = _scoreNode->getTopScore();
    _scoreNode->updateAndSaveTopScore();  // This saves if new high

    // Clean up previous
    if (_gameoverLayer)
        _gameoverLayer->removeFromParent();

    _gameoverLayer = Layer::create();
    this->addChild(_gameoverLayer, 100);

    // Dark semi-transparent background (always visible)
    auto bg = LayerColor::create(Color4B(0, 0, 0, 180), _visibleSize.width, _visibleSize.height);
    bg->setPosition(Vec2::ZERO);
    _gameoverLayer->addChild(bg, -1);

    // GAME OVER text (always)
    auto gameOverLabel = Label::createWithTTF("GAME OVER", "fonts/Darling Coffee.ttf", 72);
    gameOverLabel->setPosition(Vec2(_visibleSize.width / 2, _visibleSize.height / 2 + 150));
    gameOverLabel->setColor(Color3B::RED);
    _gameoverLayer->addChild(gameOverLabel);

    // Final Score (always)
    auto finalLabel =
        Label::createWithTTF(StringUtils::format("Final Score: %d", finalScore), "fonts/Darling Coffee.ttf", 48);
    finalLabel->setPosition(Vec2(_visibleSize.width / 2, _visibleSize.height / 2 + 50));
    finalLabel->setColor(Color3B::WHITE);
    _gameoverLayer->addChild(finalLabel);

    // NEW HIGH SCORE celebration (only if beaten/tied)
    if (finalScore >= topScore)
    {
        auto newHigh = Label::createWithTTF("NEW HIGH SCORE!!", "fonts/Darling Coffee.ttf", 56);
        newHigh->setColor(Color3B::MAGENTA);
        newHigh->setPosition(Vec2(_visibleSize.width / 2, _visibleSize.height / 2 + 100));
        newHigh->runAction(
            RepeatForever::create(Sequence::create(ScaleTo::create(0.4f, 1.3f), ScaleTo::create(0.4f, 1.0f), nullptr)));
        _gameoverLayer->addChild(newHigh);
    }

    // Restart button (always)
    auto restartButton = ui::Button::create();
    restartButton->loadTextures("replay.png", "replay.png", "", ui::Widget::TextureResType::PLIST);
    restartButton->setPosition(Vec2(_visibleSize.width / 2, _visibleSize.height / 2 - 100));
    restartButton->setScale(1.2f);
    _gameoverLayer->addChild(restartButton);

    restartButton->addClickEventListener([this](Object* sender) {
        this->unscheduleAllCallbacks();
        getEventDispatcher()->removeEventListenersForTarget(this);
        Director::getInstance()->replaceScene(TransitionFade::create(0.3f, WorldScene::create()));
    });
}
// void WorldScene::restartGame()
//
//{
//     /*static bool restarting = false;
//     if (restarting)
//         return;
//     restarting = true;*/
//     Director::getInstance()->replaceScene(TransitionFade::create(0.15f, WorldScene::create()));
// }
void WorldScene::addPlayer()
{
    Vec2 origin  = Director::getInstance()->getVisibleOrigin();
    _playerPlane = Player_entity::create();
    _playerPlane->setScale(0.5f);
    // Fix: Multiply the content size by the scale
    Size s = _playerPlane->getContentSize();
    s.width *= 0.5f;
    s.height *= 0.5f;
    auto planeshape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2(-75, -45));
    _playerPlane->setPhysicsBody(
        createBody(planeshape, false, false, PLAYER_BIT, ENEMY_BIT | COIN_BIT, ENEMY_BIT | GROUND_BIT));
    _playerPlane->setPosition(Vec2(_visibleSize.width * 0.3f, _visibleSize.height / 2 + origin.y));
    _playerPlane->idle();
    addChild(_playerPlane, 10);
}

Animation* WorldScene::createBlastAnimation()
{
    // Create an array to hold the frames of the animation
    Vector<SpriteFrame*> animFrames;
    animFrames.reserve(9);

    char str[100] = {0};
    for (int i = 1; i <= 9; i++)
    {
        // Create the file name string for each frame of the animation and add it to the array
        sprintf(str, "explosion_0%d.png", i);
        auto frame = SpriteFrameCache::getInstance()->getSpriteFrameByName(str);
        animFrames.pushBack(frame);
    }
    // Create a sprite
    auto blastSprite = Sprite::createWithSpriteFrameName("explosion_01.png");
    this->addChild(blastSprite, 1);
    // create the animation
    auto animation = Animation::createWithSpriteFrames(animFrames, 0.1f);
    auto animate   = Animate::create(animation);
    //   Layer::create();  // Create a layer to hold the animation
    return animation;
}
void WorldScene::addEnemies()
{
    const float INITIAL_GAP = 200.0f;                            // Fixed horizontal gap between enemies
    float x                 = _visibleSize.width + INITIAL_GAP;  // Start position for first enemy
    for (int i = 0; i < _maxEnemies; i++)
    {
        if (_enemyPlane[i])
            continue;
        _enemyPlane[i] = Enemy_Entity::create();
        _enemyPlane[i]->setScaleX(-0.5f);  // Flip and scale
        _enemyPlane[i]->setScaleY(0.5f);
        // Fix: Multiply the content size by the scale
        Size s = _enemyPlane[i]->getContentSize();
        s.width *= 0.6f;
        s.height *= 0.6f;
        float randomY = getRandomPlaneYpos();
        _enemyPlane[i]->setPosition(Vec2(x, randomY));
        auto shape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2(-75, -45));
        _enemyPlane[i]->setPhysicsBody(
            createBody(shape, false, false, ENEMY_BIT, PLAYER_BIT | PROJECTILE_BIT, PLAYER_BIT | PROJECTILE_BIT));
        auto enemyBody = _enemyPlane[i]->getPhysicsBody();
        enemyBody->setVelocity(Vec2(-ENEMY_MOVE_SPEED * _enemySpeedMultiplier, 0));
        enemyBody->setTag(i);
        addChild(_enemyPlane[i]);
        // CORRECT: Add the width of the enemy + fixed gap
        x += INITIAL_GAP + ax::RandomHelper::random_int(0, 300);
    }
    AXLOG("Added %d enemies", _maxEnemies);
}

// void WorldScene::spawnCoin(float dt)
//{
//     if (_state != GameState::RUNNING)
//         return;
//     addcoins();
//     float nextSpawn = RandomHelper::random_real(1.8f, 3.5f);
//     this->scheduleOnce(AX_SCHEDULE_SELECTOR(WorldScene::spawnCoin), nextSpawn);
// }
void WorldScene::updateLayer(_scrollLayer& layer, float dt)
{
    float dx         = layer.speed * dt;
    float layerWidth = layer.s1->getContentSize().width;
    // Move both sprites
    layer.s1->setPositionX(layer.s1->getPositionX() - dx);
    layer.s2->setPositionX(layer.s2->getPositionX() - dx);
    // Loop
    if (layer.s1->getPositionX() <= -layerWidth)
        layer.s1->setPositionX(layer.s1->getPositionX() + 2 * layerWidth);
    if (layer.s2->getPositionX() <= -layerWidth)
        layer.s2->setPositionX(layer.s2->getPositionX() + 2 * layerWidth);
}
void WorldScene::onKeyPress(EventKeyboard::KeyCode keyCode, Event* event)
{
    switch (keyCode)
    {
    case EventKeyboard::KeyCode::KEY_UP_ARROW:
        keyUp = true;
        break;
    case EventKeyboard::KeyCode::KEY_DOWN_ARROW:
        keyDown = true;
        break;
    case EventKeyboard::KeyCode::KEY_LEFT_ARROW:
        keyLeft = true;
        break;
    case EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
        keyRight = true;
        break;
    case EventKeyboard::KeyCode::KEY_ESCAPE:
        keyEscape = true;
        break;
    case EventKeyboard::KeyCode::KEY_SPACE:
        if (_state == GameState::RUNNING && _playerPlane)
        {
            if (_fireMode == FireMode::SPREAD)
                fireBulletRain(5, 60.0f);
            else
                fireProjectiles();
        }
        break;
    case EventKeyboard::KeyCode::KEY_ENTER:
        if (_state == GameState::INIT && _playerPlane)
        {
            _state = GameState::RUNNING;
            _playerPlane->getPhysicsBody()->setEnabled(true);
            // Hide or remove the label
            if (_EnterLabel)
            {
                _EnterLabel->setVisible(false);  // or _EnterLabel->removeFromParent();
            }
            addEnemies();
        }

        // else if (_state == GameState::OVER)
        //{  // ← ADD THIS
        //     restartGame();
        // }
        break;
        /* if (_state == GameState::OVER)
           {
               return;
           }*/
    default:
        break;
    }
}
void WorldScene::onKeyRelease(EventKeyboard::KeyCode keyCode, Event* event)
{
    switch (keyCode)
    {
    case EventKeyboard::KeyCode::KEY_UP_ARROW:
        keyUp = false;
        break;
    case EventKeyboard::KeyCode::KEY_DOWN_ARROW:
        keyDown = false;
        break;
    case EventKeyboard::KeyCode::KEY_LEFT_ARROW:
        keyLeft = false;
        break;
    case EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
        keyRight = false;
        break;
    case EventKeyboard::KeyCode::KEY_ESCAPE:
        keyEscape = false;
        break;
    }
}
// void WorldScene::addcoins()
//{
//     auto coin = Coin::create();
//
//     int x      = _visibleSize.width + SPAWN_HORIZONTAL_OFFSET;
//     auto shape = PhysicsShapeBox::create(coin->getContentSize()*0.6f, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2::ZERO   );
//
//     coin->setPhysicsBody(createBody(shape, false, false, COIN_BIT, PLAYER_BIT, PLAYER_BIT));
//     auto CoinBody = coin->getPhysicsBody();
//     CoinBody->setVelocity(Vec2(-ENEMY_MOVE_SPEED, 0));  // initial velocity to move left
//     coin->setPosition(Vec2(x, getRandomPlaneYpos()));
//
//     // set tag to identify plane in collision
//     addChild(coin);
// }
void WorldScene::tryFire()
{
    if (_fireTimer > 0.0f || _state != GameState::RUNNING)
        return;
    _fireTimer = 0.15f;
    if (_fireMode == FireMode::SPREAD)
        fireBulletRain(5, 60.0f);
    else
        fireProjectiles();
    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}
void WorldScene::spawnEnemyAtRandomY()
{
    // Find a free slot in _enemyPlane
    for (int i = 0; i < _maxEnemyCap; i++)
    {
        if (_enemyPlane[i] == nullptr)
        {
            // Create new enemy
            _enemyPlane[i] = Enemy_Entity::create();
            _enemyPlane[i]->setScaleX(-0.5f);
            _enemyPlane[i]->setScaleY(0.5f);
            float rightmostX = getRightmostEnemyX();
            float newX       = std::max(Director::getInstance()->getWinSize().width + 100.0f, rightmostX + 200.0f);
            float newY       = getRandomPlaneYpos();
            _enemyPlane[i]->setPosition(Vec2(newX, newY));
            Size s = _enemyPlane[i]->getContentSize();
            s.width *= 0.6f;
            s.height *= 0.6f;
            auto shape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2(-75, -45));
            _enemyPlane[i]->setPhysicsBody(
                createBody(shape, false, false, ENEMY_BIT, PLAYER_BIT | PROJECTILE_BIT, PLAYER_BIT | PROJECTILE_BIT));
            _enemyPlane[i]->getPhysicsBody()->setVelocity(Vec2(-ENEMY_MOVE_SPEED * _enemySpeedMultiplier, 0));
            addChild(_enemyPlane[i]);
            break;  // Spawn only one per call             
        }
    }
}

void WorldScene::onTouchMoved(const std::vector<Touch*>& touches, Event* event)
{
    if (_state == GameState::RUNNING && _playerPlane)
    {
        for (auto touch : touches)
        {
            int id   = touch->getID();
            Vec2 pos = touch->getLocation();

            if (pos.x < _visibleSize.width / 2)
            {
                // Left side: move joystick
                Vec2 basePos = _joystick->getPosition();
                Vec2 dir     = pos - basePos;
                float dist   = dir.length();
                if (dist > _joystickRadius)
                {
                    dir.normalize();
                    dir *= _joystickRadius;
                }

                _joystick->getChildByName("stick")->setPosition(dir);
                _joystickDir = dir / _joystickRadius;
            }
            else
            {
                // Right side: could implement continuous firing if desired
                _targetPos = pos;
                _hasTarget = true;
            }
        }
    }
}

void WorldScene::onTouchEnded(const std::vector<Touch*>& touches, Event*)
{
    for (auto touch : touches)
    {
        int id   = touch->getID();
        Vec2 pos = touch->getLocation();

        if (pos.x < _visibleSize.width / 2)
        {
            // Left side: reset joystick
            _joystick->getChildByName("stick")->setPosition(Vec2::ZERO);
            _joystickDir = Vec2::ZERO;
        }

        _activeTouches.erase(id);
    }
}

// 3. ADD THIS NEW FUNCTION to WorldScene.cpp (e.g., after showGameOverUI()):
void WorldScene::showScorePopup(const Vec2& position, int points)
{
    // "+100" popup using BMFont for perfect match with your Score HUD
    std::string pointsStr = StringUtils::format("+%d", points);
    auto popupLabel       = Label::createWithBMFont("font.fnt", pointsStr);  // Matches your Score.fnt
    if (!popupLabel)
    {
        // Fallback if BMFont missing
        popupLabel = Label::createWithTTF(pointsStr, "fonts/Darling Coffee.ttf", 42);
        if (!popupLabel)
            return;  // Ultimate safety
    }

    popupLabel->setPosition(position);
    popupLabel->setColor(Color3B::GREEN);  // Green for score!
                                           // popupLabel->enableOutline(Color4B::BLACK, 3);  // Bold & visible on sky
    popupLabel->setScale(0.1f);            // Start super tiny
    addChild(popupLabel, 25);              // Highest z: above explosions/HUD

    // 🔥 AWESOME ANIMATION SEQUENCE 🔥
    // Pop-in (elastic bounce)
    auto popIn = EaseElasticOut::create(ScaleTo::create(0.35f, 1.5f));

    // Float up + random wobble + spin + fade
    auto moveUp    = MoveBy::create(1.0f, Vec2(RandomHelper::random_real(-15.0f, 15.0f), 100.0f));
    auto fadeOut   = FadeOut::create(1.0f);
    auto spin      = RotateBy::create(1.0f, 360.0f);
    auto floatAway = EaseSineOut::create(Spawn::create(moveUp, fadeOut, spin, nullptr));
    popupLabel->runAction(Sequence::create(popIn, DelayTime::create(0.1f), floatAway, RemoveSelf::create(), nullptr));
    // Score sound (add if you have one)
    AudioEngine::play2d("sfx_point.wav", false, 0.6f);
}
