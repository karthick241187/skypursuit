//
// Created by oscar on 3/13/2024.
//
#pragma once

#include "axmol.h"
#include "Settings.h"
#include "Enemy_Entity.h"
// #    include "Player_entity.h"
// #    include "Projectiles.h"
#include "Score.h"
#include "audio/AudioEngine.h"
#include "FormationManager.h"
#include "GameEnums.h"

class PowerUp;
class Player_entity;

class Projectiles;
class Formation;

USING_NS_AX;

class WorldScene : public ax::Scene
{
public:
    Vec2 _winSize;
    FormationManager* _formationManager;

public:                           // firing variables / and function
    float _fireRate     = 0.25f;  // Fire every 0.25 seconds (adjust for feel)
    float _fireTimer    = 0.0f;   // Accumulator
    FireMode _fireMode  = FireMode::NORMAL;
    float _powerUpTimer = 0.0f;
    int _coinCount      = 0;
    float _fireCooldown = 0.15f;
    void spawnPowerUp(const Vec2& position, PowerUpType type);
    float _planeMoveSpeed = 500.0f;  // Pixels per second (tune this: 400-600 feels good)
    void addLife();
    void resetPowerUpEffects();
    void fireTriple();
    void fireDouble();
    void fireProjectiles();
    PowerUp* _powerUp = nullptr;
    Vec2 _powerUpPos;

    ProjectileStyle _projectileStyle = ProjectileStyle::NORMAL;


public:  // Methods
    // implement the "static create()" method manually
    static Scene* create();
    virtual bool init();
    virtual void update(float dt);
    void spawnExplosion(const Vec2& pos);
    void startFormation();

    void updateFiringTimer(float dt);

public:
    void addPlayer();
    bool onPhysicsContactBegin(const PhysicsContact& contact);

    void onKeyPress(EventKeyboard::KeyCode keyCode, Event* event);
    void onKeyRelease(EventKeyboard::KeyCode keyCode, Event* event);
    struct _scrollLayer
    {
        Sprite* s1;
        Sprite* s2;
        float speed;
    };
    void fireSingleBullet(const Vec2& position, float angleRad, ProjectileStyle style);
    Animation* createBlastAnimation();
    void addTrees();
    void addUi();
    void addScore(int delta);
    void scrollGround();

    void updateLayer(_scrollLayer& layer, float dt);

    void fireBulletRain(int bulletCount, float spreadAngle);
    void showGameOverUI();

    bool onTouchBegan(const std::vector<Touch*>& touches, Event* event);
    void onTouchMoved(const std::vector<Touch*>& touches, Event* event);
    void onTouchEnded(const std::vector<Touch*>& touches, Event* event);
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

    Vec2 _targetPos;          // Where the player tapped
    bool _hasTarget = false;  // Is there an active target?

    float _enemySpeedMultiplier  = 1.0f;
    float _difficultyTimer       = 0.0f;
    int _difficultyLevel         = 0;
    int _lastDifficultyIncreased = -1;

    Label* _gameOverLabel  = nullptr;
    Label* _restartLabel   = nullptr;
    float _enemySpawnTimer = 0.0f;
    Vec2 _visibleSize;
    Vector<Projectiles*> _projectilesToRemove;  // optional, if you want extra safety
    int _maxEnemyCap = 3;
    int _maxEnemies  = 10;

    // Joystick
    Layer* _joystick = nullptr;
    Vec2 _joystickDir;              // normalized direction
    float _joystickRadius = 50.0f;  // max distance stick can move from base
    std::map<int, Vec2> _activeTouches;
    int _musicGamePlayID = -1;

    // Formation
    Formation* _formation;
    Formation* _formation2;
    //===================== Physics  =======================
public:
    bool isPlayer(Node* node);
    bool isPowerUp(Node* node);
    bool isEnemy(Node* n);
    bool isProjectile(Node* n);

public:  //  EnemyRemoval
    Vector<Node*> _nodesToRemove;
    void queueNodeForRemoval(Node* n);

    void clearCurrentPowerUp();

public:  // update Helpers
    void updateCleanup();
    void updateDifficulty(float dt);
    void updateProjectiles();
    void updateParallax(float dt);
    void updatePlayer(float dt);
    void updatePowerUps(float dt);

public:  // Collision
    void handleProjectileEnemyCollision(Node* a, Node* b);
    void handlePlayerPowerUpCollision(Node* playerNode, Node* powerupNode);

public:  // Projectiles
    void tryFire();
    void applyFireMode(FireMode mode, float duration);

public:  // inspector
    //virtual void onEnter() override;
    //virtual void onExit() override;
};
