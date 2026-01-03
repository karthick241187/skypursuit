#include "WorldScene.h"
#include "ui/CocosGUI.h"
#include "GameOver.h"
#include "PhysicsHelper.h"
#include "Shake.h"
#include "Formation.h"
#include <cmath>
#include "Projectiles.h"
#include "Player_entity.h"
#include "PowerUp.h"
//+
USING_NS_AX;

using namespace ax::ui;

// ================== LIFECYCLE ==================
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
    //  getPhysicsWorld()->setDebugDrawMask(0xffff);

    _visibleSize     = Director::getInstance()->getVisibleSize();  // later remove tihs.
    _winSize         = Director::getInstance()->getWinSize();
    auto spritecache = SpriteFrameCache::getInstance();
    spritecache->addSpriteFramesWithFile("Plane.plist");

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

    _forest_sky      = createScrollLayer_func("forest_sky.png", 50.0f, 0);
    _forest_mountain = createScrollLayer_func("forest_mountain.png", 90.0f, 1);
    _forest_back     = createScrollLayer_func("forest_back.png", 150.0f, 2);
    _forest_mid      = createScrollLayer_func("forest_mid.png", 200.0f, 3);
    _forest_long     = createScrollLayer_func("forest_long.png", 200.0f, 4);
    _forest_short    = createScrollLayer_func("forest_short.png", 200.0f, 5);
    _forest_moon     = createScrollLayer_func("forest_moon.png", 200.0f, 6);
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
    _touchListener                     = EventListenerTouchAllAtOnce::create();
    _touchListener->onTouchesBegan     = AX_CALLBACK_2(WorldScene::onTouchBegan, this);
    _touchListener->onTouchesMoved     = AX_CALLBACK_2(WorldScene::onTouchMoved, this);
    _touchListener->onTouchesEnded     = AX_CALLBACK_2(WorldScene::onTouchEnded, this);
    _touchListener->onTouchesCancelled = AX_CALLBACK_2(WorldScene::onTouchEnded, this);
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(_touchListener, this);
    return true;
}
void WorldScene::update(float dt)
{
    if (_state != GameState::RUNNING)
        return;

    if (keyEscape)
        Director::getInstance()->end();

    updateFiringTimer(dt);
    tryFire();
    updateCleanup();
    updateDifficulty(dt);
    updateProjectiles();
    updateParallax(dt);
    updatePlayer(dt);
    updatePowerUps(dt);
}

//===================== Physics  =======================
bool WorldScene::onPhysicsContactBegin(const PhysicsContact& contact)
{
    auto a = contact.getShapeA()->getBody()->getNode();
    auto b = contact.getShapeB()->getBody()->getNode();

    if (!a || !b)
        return false;
    handleProjectileEnemyCollision(a, b);

    // NEW: Player + PowerUp
    if ((isPlayer(a) && isPowerUp(b)) || (isPlayer(b) && isPowerUp(a)))
    {
        Node* playerNode  = isPlayer(a) ? a : b;
        Node* powerupNode = isPowerUp(a) ? a : b;

        handlePlayerPowerUpCollision(playerNode, powerupNode);
        return false;  // Consume contact
    }
    return false;
}
bool WorldScene::isEnemy(Node* n)
{
    auto body = n->getPhysicsBody();
    return body && (body->getCategoryBitmask() & ENEMY_BIT);
}
bool WorldScene::isProjectile(Node* n)
{
    auto body = n->getPhysicsBody();
    return body && (body->getCategoryBitmask() & PROJECTILE_BIT);
}
bool WorldScene::isPlayer(Node* node)
{
    if (!node || !node->getPhysicsBody())
        return false;
    return (node->getPhysicsBody()->getCategoryBitmask() & PLAYER_BIT) == PLAYER_BIT;
}
bool WorldScene::isPowerUp(Node* node)
{
    if (!node || !node->getPhysicsBody())
        return false;
    return (node->getPhysicsBody()->getCategoryBitmask() & POWERUP_BIT) == POWERUP_BIT;
}

// ================== COLLISION ==================
void WorldScene::handleProjectileEnemyCollision(Node* a, Node* b)
{
    Enemy_Drone* enemy = nullptr;
    Node* projectile   = nullptr;

    if (isEnemy(a) && isProjectile(b))
    {
        enemy      = static_cast<Enemy_Drone*>(a);
        projectile = b;
    }
    else if (isEnemy(b) && isProjectile(a))
    {
        enemy      = static_cast<Enemy_Drone*>(b);
        projectile = a;
    }

    if (!enemy)
        return;
    // Apply damage instead of instant death
    enemy->takeDamage(25.0f);  // ← Adjust damage per bullet (20-50 common)
                               // enemy->onHit();
    queueNodeForRemoval(projectile);
}
void WorldScene::handlePlayerPowerUpCollision(Node* playerNode, Node* powerupNode)
{
    // We don't need the playerNode for anything right now
    // (you could add invincibility flash or sound here later)

    PowerUp* powerup = dynamic_cast<PowerUp*>(powerupNode);
    if (!powerup)
        return;

    // This triggers the power-up effect (spread fire, etc.) and removes it
    powerup->activate();
}

// ================== INPUT ==================//
bool WorldScene::onTouchBegan(const std::vector<Touch*>& touches, Event* event)
{
    if ((_state == GameState::RESTARTING || _state == GameState::OVER))
        return true;

    // if (_state == GameState::OVER)
    //{
    //  //   restartGame();
    //     return true;
    // }

    if (_state == GameState::INIT && _playerPlane)
    {
        _state = GameState::RUNNING;

        // Enable player physics
        if (_playerPlane)
        {
            AXLOG("Enabling player physics body");
            _playerPlane->getPhysicsBody()->setEnabled(true);
        }
        // Hide "Touch to Start" label
        if (_EnterLabel)
            _EnterLabel->setVisible(false);

        startFormation();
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
    }

    /*  if (_fireMode == FireMode::SPREAD)
          fireBulletRain(5, 60.0f);
      else
          fireProjectiles();*/

    return true;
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
                // Check the need of
                // This!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!??????????????????????????????????????????????????????????????????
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

// ================== COMBAT ==================
void WorldScene::fireProjectiles()  // NORMAL mode
{
    if (!_playerPlane)
        return;
    fireSingleBullet(_playerPlane->getPosition(), 0.0f, ProjectileStyle::NORMAL);
    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}
void WorldScene::fireSingleBullet(const Vec2& position, float angleRad, ProjectileStyle style)
{
    if (!_playerPlane)
        return;
    auto bullet = Projectiles::create(style);

    bullet->setPosition(position);
    bullet->setRotation(AX_RADIANS_TO_DEGREES(angleRad));  // Optional: rotate to face direction
                                                           //  bullet->setScale(0.5f);

    Size s = bullet->getContentSize();
    s.width *= 0.2f;
    s.height *= 0.3f;  // Adjust for the offset in the sprite
    auto shape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT, Vec2(-60, -60));
    bullet->setPhysicsBody(createBody(shape, false, false, PROJECTILE_BIT, ENEMY_BIT | GROUND_BIT, ENEMY_BIT));

    float vx = cos(angleRad) * PROJECTILE_SPEED;
    float vy = sin(angleRad) * PROJECTILE_SPEED;

    bullet->getPhysicsBody()->setVelocity(Vec2(vx, vy));
    bullet->getPhysicsBody()->setTag(PROJECTILE_TAG);

    addChild(bullet, 10);
    _torpedos.pushBack(bullet);
    // AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}
void WorldScene::fireBulletRain(int bulletCount, float spreadAngle)
{
    Vec2 playerPos   = _playerPlane->getPosition();
    float startAngle = -spreadAngle / 2.0f;
    float angleStep  = spreadAngle / (bulletCount - 1);

    for (int i = 0; i < bulletCount; i++)
    {
        float angleRad = AX_DEGREES_TO_RADIANS(startAngle + i * angleStep);
        fireSingleBullet(playerPos, angleRad, ProjectileStyle::SPREAD);
    }
    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}
void WorldScene::fireTriple()
{
    Vec2 playerPos = _playerPlane->getPosition();

    // Center bullet
    fireSingleBullet(playerPos, 0.0f, ProjectileStyle::TRIPLE);

    // Two angled bullets
    fireSingleBullet(playerPos, AX_DEGREES_TO_RADIANS(15.0f), ProjectileStyle::TRIPLE);
    fireSingleBullet(playerPos, AX_DEGREES_TO_RADIANS(-15.0f), ProjectileStyle::TRIPLE);

    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}
void WorldScene::fireDouble()
{
    Vec2 playerPos = _playerPlane->getPosition();

    // Two parallel bullets, offset left/right
    fireSingleBullet(playerPos + Vec2(-20, 10), 0.0f, ProjectileStyle::DOUBLE);
    fireSingleBullet(playerPos + Vec2(20, 10), 0.0f, ProjectileStyle ::DOUBLE);

    AudioEngine::play2d("sfx_Laser_Normal_D.wav");
}
void WorldScene::tryFire()
{
    if (_fireTimer > 0.0f || _state != GameState::RUNNING || !_playerPlane)
        return;

    float fireRate = 0.15f;  // default

    if (_fireMode == FireMode::RAPID)
        fireRate = 0.07f;  // much faster firing!

    _fireTimer = fireRate;

    switch (_fireMode)
    {
    case FireMode::NORMAL:
        fireProjectiles();  // single straight
        break;

    case FireMode::SPREAD:
        fireBulletRain(5, 60.0f);
        break;

    case FireMode::TRIPLE:
        fireTriple();
        break;

    case FireMode::DOUBLE:
        fireDouble();
        break;

    case FireMode::RAPID:
        fireProjectiles();  // same as normal but faster rate
        break;
    }
}
void WorldScene::applyFireMode(FireMode mode, float duration)
{
    _fireMode     = mode;
    _powerUpTimer = duration;
    switch (mode)
    {
    case FireMode::NORMAL:
        _projectileStyle = ProjectileStyle::NORMAL;
        break;

    case FireMode::SPREAD:
        _projectileStyle = ProjectileStyle::SPREAD;
        break;

    case FireMode::TRIPLE:
        _projectileStyle = ProjectileStyle::TRIPLE;
        break;

    case FireMode::DOUBLE:
        _projectileStyle = ProjectileStyle::DOUBLE;
        break;

    case FireMode::RAPID:
        _projectileStyle = ProjectileStyle::RAPID;
        break;
    }

    // AXLOG("Fire mode changed to %d for %.1f seconds", (int)mode, duration);
}

// ================== POWERUP ==================
void WorldScene::spawnPowerUp(const Vec2& position, PowerUpType type)
{
    _powerUp = PowerUp::create(type);
    if (_powerUp)
    {
        AXLOG("PowerUp created and positioned at: %.0f, %.0f", position.x, position.y);
        _powerUpPos = position;

        this->addChild(_powerUp, 15);
    }
}
void WorldScene::addLife() {}
void WorldScene::resetPowerUpEffects()
{
    _fireMode        = FireMode::NORMAL;  // Back to single shot
    _projectileStyle = ProjectileStyle::NORMAL;

    _powerUpTimer = 0.0f;
}

// ================== EFFECTS ==================
void WorldScene::spawnExplosion(const Vec2& pos)
{
    auto sprite = Sprite::createWithSpriteFrameName("explosion_01.png");
    sprite->setPosition(pos);
    addChild(sprite, 10);
    auto animate = Animate::create(_blastAnim);
    sprite->runAction(Sequence::create(animate, RemoveSelf::create(), nullptr));
    showScorePopup(pos, SCORE_INCREMENT);
}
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

// ================== UI ==================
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

    // Dark semi-transparent back
    // (always visible)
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

// ================== LIFETIME ==================
void WorldScene::queueNodeForRemoval(Node* n)
{
    _nodesToRemove.pushBack(n);
}
void WorldScene::clearCurrentPowerUp()
{
    _powerUp = nullptr;  // Now safe to access in updatePowerUps()
}

// ================== HELPERS ==================
void WorldScene::addPlayer()
{
    Vec2 origin  = Director::getInstance()->getVisibleOrigin();
    _playerPlane = Player_entity::create();
    // _playerPlane->setScale(0.5f);
    // Fix: Multiply the content size by the scale
    Size s = _playerPlane->getContentSize();
    s.width *= 0.5f;
    s.height *= 0.5f;
    auto planeshape = PhysicsShapeBox::create(s, PHYSICSSHAPE_MATERIAL_DEFAULT);
    _playerPlane->setPhysicsBody(
        createBody(planeshape, false, false, PLAYER_BIT, ENEMY_BIT | POWERUP_BIT, ENEMY_BIT | GROUND_BIT));
    _playerPlane->setPosition(Vec2(_visibleSize.width * 0.3f, _visibleSize.height / 2 + origin.y));
    _playerPlane->idle();
    addChild(_playerPlane, 10);
}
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

// ================== Formation ==================
void WorldScene::startFormation()
{
    // === START ENEMY WAVES ===
    // Create the manager
    _formationManager = FormationManager::create(this);  // 'this' = WorldScene
    this->addChild(_formationManager);

    // Now define your waves — super clean!
    _formationManager->spawnWave(FormationPattern::LINE, FormationPattern::CIRCLE, 1.0f);   // Wave 1 after 2 sec
    _formationManager->spawnWave(FormationPattern::LINE, FormationPattern::CIRCLE, 12.0f);  // Wave 1 after 2 sec

    _formationManager->spawnWave(FormationPattern::LINE, FormationPattern::GRID, 10.0f);  // Wave 2 after 10 sec
    _formationManager->spawnWave(FormationPattern::STAGGERED, FormationPattern::STAGGERED,
                                 18.0f);  // Wave 3 instant form
    _formationManager->spawnWave(FormationPattern::CIRCLE, FormationPattern::CIRCLE,
                                 25.0f);  // Swirling circle ambush
}

// ================== UPDATE ==================
void WorldScene::updateCleanup()
{
    // Remove nodes queued during physics contacts (enemies, projectiles, etc.)
    for (auto n : _nodesToRemove)
    {
        AXLOG("nodes to remove");
        if (n && n->getParent())
            n->removeFromParent();
    }
    _nodesToRemove.clear();
}
void WorldScene::updateDifficulty(float dt)
{
    //    // TODO: difficulty scaling (enemy speed, spawn rate)
}
void WorldScene::updateProjectiles()
{  // Remove off-screen projectiles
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
}
void WorldScene::updateParallax(float dt)
{  // Parallax
    float speedFactor = 0.0f;
    if (_playerPlane)
        speedFactor = clampf(_playerPlane->getPhysicsBody()->getVelocity().length() / 800.0f, 0.0f, 1.0f);

    _forest_sky.speed      = 50 + speedFactor * 40;
    _forest_moon.speed     = 10 + speedFactor * 1;
    _forest_mountain.speed = 75 + speedFactor * 80;
    _forest_back.speed     = 100 + speedFactor * 100;
    _forest_mid.speed      = 125 + speedFactor * 100;
    _forest_long.speed     = 150 + speedFactor * 100;
    _forest_short.speed    = 175 + speedFactor * 10;

    updateLayer(_forest_sky, dt);
    updateLayer(_forest_moon, dt);
    updateLayer(_forest_mountain, dt);
    updateLayer(_forest_back, dt);
    updateLayer(_forest_mid, dt);
    updateLayer(_forest_long, dt);
    updateLayer(_forest_short, dt);
}
void WorldScene::updatePlayer(float dt)
{
    // Player movement
    if (!_playerPlane)
        return;

    // state check removed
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
void WorldScene::updatePowerUps(float dt)
{  // Existing power-up position update (now safe)
    if (_powerUp)
    {
        _powerUp->setPosition(_powerUpPos);
    }

    // NEW: Decrement timer and reset effects
    if (_powerUpTimer > 0.0f)
    {
        _powerUpTimer -= dt;
        if (_powerUpTimer <= 0.0f)
        {
            resetPowerUpEffects();
        }
    }
}
void WorldScene::updateFiringTimer(float dt)
{
    if (_fireTimer > 0.0f)
        _fireTimer -= dt;
}

// ================== Inspector ==================
// void WorldScene::onEnter()
//{
//    ax::Scene::onEnter();
//    ax::extension::Inspector::getInstance()->openForScene(this);
//}
// void WorldScene::onExit()
//{
//    ax::extension::Inspector::getInstance()->close();
//    ax::Scene::onExit();
//}
