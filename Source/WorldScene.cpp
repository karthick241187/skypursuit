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
#include "Inspector/Inspector.h"
#include "ImGui/imgui.h"
#include "BossA.h"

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

    getPhysicsWorld()->setGravity(Vec2::ZERO);
    // getPhysicsWorld()->setDebugDrawMask(0xffff);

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

    auto blackBG = LayerColor::create(Color4B::BLACK, _visibleSize.width, _visibleSize.height);
    blackBG->setPosition(Vec2::ZERO);
    addChild(blackBG, -100);  // very back

    auto createScrollLayer_func = [&](const std::string& image, float speed, int z) {
        _scrollLayer layer;
        layer.s1 = Sprite::createWithSpriteFrameName(image);
        layer.s2 = Sprite::createWithSpriteFrameName(image);
        layer.s3 = Sprite::createWithSpriteFrameName(image);

        AXASSERT(layer.s1 && layer.s2, "Failed to create scroll layer sprites");

        layer.s1->setAnchorPoint(Vec2::ZERO);
        layer.s2->setAnchorPoint(Vec2::ZERO);
        layer.s3->setAnchorPoint(Vec2::ZERO);

        // 🔑 KEEP ASPECT RATIO — scale by WIDTH only
        float scale = _visibleSize.width / layer.s1->getContentSize().width;
        layer.s1->setScale(scale);
        layer.s2->setScale(scale);
        layer.s3->setScale(scale);

        // In createScrollLayer_func lambda — increase overlap for safety
        float h = layer.s1->getContentSize().height * scale;

        // Stack THREE tiles
        layer.s1->setPosition(Vec2(0, 0));
        layer.s2->setPosition(Vec2(0, h));
        layer.s3->setPosition(Vec2(0, 2 * h));

        layer.speed = speed;

        addChild(layer.s1, z);
        addChild(layer.s2, z);
        addChild(layer.s3, z);
        return layer;
    };

    _Blue_Nebula = createScrollLayer_func("Nebula Blue_720.png", 100.0f, 0);
    _StarsSmall  = createScrollLayer_func("Stars Small_1.png", 40.0f, 1);
    _StarsBig    = createScrollLayer_func("Stars-Big_1_1_PC.png", 80.0f, 2);

    // "Press Enter" label
    _EnterLabel = Label::createWithTTF("Press Enter / Touch to Start", "fonts/Darling Coffee.ttf", 48);
    _EnterLabel->setPosition(Vec2(_visibleSize.width * 0.5, _visibleSize.height * 0.5));
    addChild(_EnterLabel, 10);

    // Touch Input
    _inputController = InputController::create();
    addChild(_inputController);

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

    return true;
}
void WorldScene::update(float dt)
{
    // 🔑 ALWAYS process input first
    updateTouch(dt);

    // Exit can also work in any state
    if (_inputController->isExitRequested())
        Director::getInstance()->end();

    // 🔒 Only gameplay updates require RUNNING
    if (_state != GameState::RUNNING)
        return;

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

// ================== COMBAT ==================
void WorldScene::fireProjectiles()  // NORMAL mode
{
    if (!_playerPlane)
        return;

    fireSingleBullet(_playerPlane->getPosition(), 0.0f, ProjectileStyle::NORMAL);
    //  drawcircle(getPlayerMuzzlePosition(), Color4F::RED);
    AudioEngine::play2d("sfx_Laser_Normal_D.wav", false, 0.05f);
}
void WorldScene::fireSingleBullet(const Vec2& position, float angleRad, ProjectileStyle style)
{
    if (!_playerPlane)
        return;
    auto bullet = Projectiles::create(style);
    bullet->setPosition(position);

    float vx = sin(angleRad) * PROJECTILE_SPEED;
    float vy = cos(angleRad) * PROJECTILE_SPEED;

    bullet->getPhysicsBody()->setVelocity(Vec2(vx, vy));
    bullet->getPhysicsBody()->setTag(PROJECTILE_TAG);
    addChild(bullet, 10);
    _torpedos.pushBack(bullet);
    AudioEngine::play2d("sfx_Laser_Normal_D.wav", false, 0.05f);
}
void WorldScene::fireBulletRain(int bulletCount, float spreadAngle)
{
    float startAngle = -spreadAngle / 2.0f;
    float angleStep  = spreadAngle / (bulletCount - 1);

    for (int i = 0; i < bulletCount; i++)
    {
        float angleRad = AX_DEGREES_TO_RADIANS(startAngle + i * angleStep);
        fireSingleBullet(_playerPlane->getPosition(), angleRad, ProjectileStyle::SPREAD);
    }

    AudioEngine::play2d("sfx_Laser_Normal_D.wav", false, 0.05f);
}
void WorldScene::fireTriple()
{
    Vec2 pos = _playerPlane->getPosition();

    fireSingleBullet(pos, 0.0f, ProjectileStyle::TRIPLE);
    fireSingleBullet(pos, AX_DEGREES_TO_RADIANS(15.0f), ProjectileStyle::TRIPLE);
    fireSingleBullet(pos, AX_DEGREES_TO_RADIANS(-15.0f), ProjectileStyle::TRIPLE);

    AudioEngine::play2d("sfx_Laser_Normal_D.wav", false, 0.2f);
}
void WorldScene::fireDouble()
{
    Vec2 pos = _playerPlane->getPosition();

    float offset = 20.0f * _playerPlane->getScaleX();

    fireSingleBullet(pos + Vec2(-offset, 0), 0.0f, ProjectileStyle::DOUBLE);
    fireSingleBullet(pos + Vec2(+offset, 0), 0.0f, ProjectileStyle::DOUBLE);

    AudioEngine::play2d("sfx_Laser_Normal_D.wav", false, 0.05f);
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
        // AXLOG("PowerUp created and positioned at: %.0f, %.0f", position.x, position.y);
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
    std::string pointsStr = StringUtils::format("%d", points);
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

    /* _joystick = Layer::create();

     addChild(_joystick, 10);
     _joystick->setPosition(_visibleSize.width * 0.2f, _visibleSize.height * 0.2f);

     auto joystick_base = Sprite::createWithSpriteFrameName("Joystick.png");
     joystick_base->setScale(0.35f);
     auto joystick_stick = Sprite::createWithSpriteFrameName("LargeHandleFilledGrey.png");
     joystick_stick->setScale(0.35f);
     joystick_stick->setName("stick");

     _joystick->addChild(joystick_base);
     _joystick->addChild(joystick_stick);

     _joystick->setContentSize(joystick_base->getContentSize());*/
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
    _playerPlane->setPosition(Vec2(_visibleSize.width * 0.5f, _visibleSize.height * 0.15f));
    _playerPlane->idle();
    addChild(_playerPlane, 10);
}
void WorldScene::updateLayer(_scrollLayer& layer, float dt)
{
    float dy = layer.speed * dt;
    float h  = layer.s1->getContentSize().height * layer.s1->getScaleY();

    Sprite* sprites[3] = {layer.s1, layer.s2, layer.s3};

    // Move all down
    for (auto s : sprites)
    {
        s->setPositionY(s->getPositionY() - dy);
    }

    // Recycle any sprite that goes fully below screen
    for (auto s : sprites)
    {
        if (s->getPositionY() <= -h)
        {
            // Find the current highest sprite
            float maxY = sprites[0]->getPositionY();
            for (auto other : sprites)
                maxY = std::max(maxY, other->getPositionY());

            s->setPositionY(maxY + h);
        }
    }
}

// ================== Formation ==================

void WorldScene::startFormation()
{
    if (_formationManager)
        return;  // 🔒 already started
    _formationManager = FormationManager::create(this);
    this->addChild(_formationManager);

    // 🔑 CREATE LABEL FIRST
    createWaveLabel();

    // 🔑 IMPLEMENTATION OF onWaveCleared
    _formationManager->onWaveCleared = [this]() { this->spawnNextWave(); };

    _currentWave = 0;
    spawnNextWave();
}
void WorldScene::spawnNextWave()
{
    _currentWave++;

    if (_waveLabel)
        _waveLabel->setString("Wave: " + std::to_string(_currentWave));

    AXLOG("=== Spawning Wave %d ===", _currentWave);

    if (_currentWave > TOTAL_WAVES)
    {
        // "Press Enter" label
        auto bosslabel = Label::createWithTTF("Boss is coming", "fonts/Darling Coffee.ttf", 48);
        bosslabel->setPosition(Vec2(_visibleSize.width * 0.5, _visibleSize.height * 0.5));
        addChild(bosslabel, 10);

        createBoss();

        return;
    }

    auto winSize = Director::getInstance()->getWinSize();

    switch (_currentWave)
    {
    case 1:
    {
        // 🚀 Wave 1 — Enter from RIGHT side (off-screen)
        Vec2 topMiddle(winSize.width / 2, winSize.height + 200.0f);  // 🔑 OFF-SCREEN TOP
        _formationManager->spawnWave(FormationPattern::LINE, FormationPattern::LINE,
                                     1.5f,      // delay
                                     15,        // enemy count
                                     0.5f,      // stopX: 65% width (where they stop horizontally)
                                     0.5f,      // stopY: 50% height (not used for horizontal entry)
                                     topMiddle  // Spawn position
        );

        break;
    }

    case 2:
    {
        // 🚀 Wave 2 — Enter from TOP, transition to CIRCLE
        Vec2 topMiddle(winSize.width / 2, winSize.height + 200.0f);  // 🔑 OFF-SCREEN TOP
        _formationManager->spawnWave(FormationPattern::LINE, FormationPattern::GRID, 1.5f, 16,
                                     0.5f,  // stopX: not used for vertical entry
                                     0.5f,  // stopY: 60% height (where they stop vertically)
                                     topMiddle);
        break;
    }

    case 3:
    {
        // 🚀 Wave 3 — Enter from LEFT side
        Vec2 leftSide(winSize.width / 2, winSize.height + 200.0f);  // 🔑 OFF-SCREEN LEFT
        _formationManager->spawnWave(FormationPattern::LINE, FormationPattern::GRID, 1.5f, 15,
                                     0.5f,  // stopX: 35% width (stop on left side)
                                     0.5f,  // stopY: not used
                                     leftSide);
        break;
    }

    case 4:
    {
        // 🚀 Wave 4 — Enter from BOTTOM (surprise attack!)
        Vec2 bottomMiddle(winSize.width / 2, winSize.height + 200.0f);  // 🔑 OFF-SCREEN BOTTOM
        _formationManager->spawnWave(FormationPattern::STAGGERED, FormationPattern::LINE, 1.5f, 15,
                                     0.5f,  // stopX: not used
                                     0.5f,  // stopY: 40% height (stop near bottom)
                                     bottomMiddle);
        break;
    }

        // default:
        //     AXLOG("⚠️ Unknown wave number: %d", _currentWave);
        //     break;
    }
}
void WorldScene::createWaveLabel()
{
    _waveLabel = Label::createWithSystemFont("Wave: 0", "Arial", 24);
    _waveLabel->setPosition(Vec2(100, Director::getInstance()->getWinSize().height - 40));
    _waveLabel->setAnchorPoint(Vec2(0, 1));
    _waveLabel->setColor(Color3B::YELLOW);
    this->addChild(_waveLabel, 100);
}

// ================== BOSSA ==================
void WorldScene::createBoss()
{
    auto boss = BossA::create();  // static factory
    boss->setPosition(Vec2(_winSize.width * 0.5f, _winSize.height + 200));
    this->addChild(boss);  // attach to scene

    auto slideIn = MoveTo::create(5.0f, Vec2(_winSize.width * 0.5f, _winSize.height * 0.6f));

    auto ease = EaseOut::create(slideIn, 2.0f);

    auto shake = Sequence::create(MoveBy::create(0.05f, Vec2(0, -10)), MoveBy::create(0.05f, Vec2(0, 10)), nullptr);

    boss->runAction(Sequence::create(ease, shake, nullptr));
}

// ================== UPDATE ==================
void WorldScene::updateCleanup()
{
    // Remove nodes queued during physics contacts (enemies, projectiles, etc.)
    for (auto n : _nodesToRemove)
    {
        // AXLOG("nodes to remove");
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
{
    for (int i = (int)_torpedos.size() - 1; i >= 0; --i)
    {
        auto bullet = _torpedos.at(i);
        if (!bullet || !bullet->getParent())
        {
            _torpedos.erase(i);
            continue;
        }

        Vec2 pos  = bullet->getPosition();
        Size size = bullet->getContentSize();

        // Off-screen check (ALL directions)
        if (pos.y > _visibleSize.height + size.height || pos.y < -size.height || pos.x < -size.width ||
            pos.x > _visibleSize.width + size.width)
        {
            bullet->removeFromParent();
            _torpedos.erase(i);
        }
    }
}

void WorldScene::updateParallax(float dt)
{  // Parallax
    float speedFactor = 0.0f;
    if (_playerPlane)
        speedFactor = clampf(_playerPlane->getPhysicsBody()->getVelocity().length() / 800.0f, 0.0f, 1.0f);

    _Blue_Nebula.speed = 210 + speedFactor * 1;
    _StarsSmall.speed  = 40 + speedFactor * 5;
    _StarsBig.speed    = 80 + speedFactor * 8;
    updateLayer(_Blue_Nebula, dt);
    updateLayer(_StarsSmall, dt);
    updateLayer(_StarsBig, dt);
}
void WorldScene::updatePlayer(float dt)
{
    // Player movement
    if (!_playerPlane)
        return;
    float moveSpeed = 600.0f;  // tweak this

    Vec2 pos = _playerPlane->getPosition();

    Vec2 input = _inputController->getMoveDelta();
    pos += input * moveSpeed * dt;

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
void WorldScene::updateTouch(float dt)
{  // 🔑 START GAME HANDLING
    if (_state == GameState::INIT && _inputController->isStartRequested())
    {
        _inputController->consumeStartRequest();

        _state = GameState::RUNNING;

        if (_playerPlane)
            _playerPlane->getPhysicsBody()->setEnabled(true);

        if (_EnterLabel)
            _EnterLabel->setVisible(false);

        startFormation();
    }

    if (_state != GameState::RUNNING)
        return;
}

// ================== Inspector ==================
void WorldScene::onEnter()
{
    ax::Scene::onEnter();
    ax::extension::Inspector::getInstance()->openForScene(this);
}
void WorldScene::onExit()
{
    ax::extension::Inspector::getInstance()->close();
    ax::Scene::onExit();
}

void WorldScene::drawcircle(Vec2 pos, Color4F color)
{
    auto circle = DrawNode::create();

    circle->drawSolidCircle(pos, 20.0f, 90.0f, 15, color);

    addChild(circle, 10);
}
