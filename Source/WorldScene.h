//
// Created by oscar on 3/13/2024.
//
#pragma once
#ifndef FLAPPYBIRD_WORLDSCENE_H
#    define FLAPPYBIRD_WORLDSCENE_H

#    include "axmol.h"
#    include "Settings.h"
#    include "Enemy_Entity.h"
#    include "Player_entity.h"
#    include "Projectiles.h"
#    include "Score.h"
//#    include "Coin.h"


USING_NS_AX;

enum GameState
{
    INIT = 0,
    RUNNING,
    HIT,
    PAUSE,
    OVER,
    RESTARTING
};

class WorldScene : public ax::Scene
{
public:
    // implement the "static create()" method manually
    static ax::Scene* create();
    virtual bool init();
    virtual void update(float dt);

private:
    void addPlayer();
    int getRandomPlaneYpos();
    bool onPhysicsContactBegin(const PhysicsContact& contact);
    void spawnSpillingCoins(const Vec2& enemyPos);

    // void restartGame();
    void doShake();
    // void addEnemies();
    // void spawnEnemy();
    void onKeyPress(EventKeyboard::KeyCode keyCode, Event* event);
    void onKeyRelease(EventKeyboard::KeyCode keyCode, Event* event);
    struct _scrollLayer
    {
        Sprite* s1;
        Sprite* s2;
        float speed;
    };
    void fireProjectiles();
    Animation* createBlastAnimation();
    void spawnExplosion(const Vec2& pos);
    void addTrees();
    void addUi();
    void addScore(int delta);
    void scrollGround();
    // void addcoins();
    //   void spawnCoin(float dt);
    void updateLayer(_scrollLayer& layer, float dt);
    void fireBulletRain(int bulletCount, float spreadAngle);
    void showGameOverUI();
    void activateSpreadPowerUp();
    float getRightmostEnemyX() const;
    void spawnEnemyAtRandomY();
    void tryFire();
    void addEnemies();
    bool onTouchBegan(const std::vector<Touch*>& touches,  Event* event);
    void onTouchMoved(const std::vector<Touch*>& touches, Event* event);
    void onTouchEnded(const std::vector<Touch*>& touches,  Event* event);
    void showScorePopup(const Vec2& position, int points);

private:
    bool keyUp     = false;
    bool keyDown   = false;
    bool keyLeft   = false;
    bool keyRight  = false;
    bool keyEscape = false;

    // pause resume variables
    float _storedEnemySpeed      = 0.0f;
    float _storedProjectileSpeed = 0.0f;  // if needed, but projectiles usually die fast
    bool _wasPhysicsPaused       = false;

    Sprite* _instruction;
    Sprite* _readyLabel;
    // int _score;
    Player_entity* _playerPlane;
    //  Enemy_Entity* _enemyPlane;
    Enemy_Entity* _enemyPlane[15];

    GameState _state;
    // Node* _gameNode;
    EventListenerTouchAllAtOnce* _touchListener;
    EventListenerKeyboard* _keyboardListener;
    Animation* _blastAnim;
    Label* _EnterLabel;
    Vec2 _worldPos;
    Vector<Projectiles*> _torpedos;
    Layer* _uiLayer;
    Layer* _gameoverLayer;
    Label* _scoreLabel;

    Score* _scoreNode;
    _scrollLayer _cloud;
    _scrollLayer _farMountain;
    _scrollLayer _midMountain;
    _scrollLayer _foreMountain;
    _scrollLayer _trees;
    _scrollLayer _ground;

    Vec2 _targetPos;                 // Where the player tapped
    bool _hasTarget       = false;   // Is there an active target?
    float _planeMoveSpeed = 500.0f;  // Pixels per second (tune this: 400-600 feels good)

    float _enemySpeedMultiplier  = 1.0f;
    float _difficultyTimer       = 0.0f;
    int _difficultyLevel         = 0;
    int _lastDifficultyIncreased = -1;
    enum class FireMode
    {
        NORMAL,
        SPREAD
    };

 
    FireMode _fireMode     = FireMode::NORMAL;
    float _powerUpTimer    = 0.0f;
    int _coinCount         = 0;
    float _fireCooldown    = 0.15f;
    float _fireTimer       = 0.0f;

    Label* _gameOverLabel  = nullptr;
    Label* _restartLabel   = nullptr;
    float _enemySpawnTimer = 0.0f;
    Vec2 _visibleSize;
    Vector<Node*> _nodesToRemove;
    Vector<Projectiles*> _projectilesToRemove;  // optional, if you want extra safety
    int _maxEnemyCap = 3;
    int _maxEnemies  = 10;

    // Joystick
    Layer* _joystick = nullptr;
    Vec2 _joystickDir;              // normalized direction
    float _joystickRadius = 50.0f;  // max distance stick can move from base
    std::map<int, Vec2> _activeTouches;
    int _musicGamePlayID = -1;
};

#endif  // FLAPPYBIRD_WORLDSCENE_H
