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
public:  // ================== LIFECYCLE ==================
    Player_entity* _playerPlane;
    Enemy_Entity* _enemyPlane[15];
    GameState _state;
    int _musicGamePlayID = -1;

public:
    static Scene* create();
    virtual bool init();
    virtual void update(float dt);

public:  // BG Parallax
    struct _scrollLayer
    {
        Sprite* s1;
        Sprite* s2;
        Sprite* s3;  
        float speed;
    };
 
    _scrollLayer _Blue_Nebula;
    _scrollLayer _StarsSmall;
    _scrollLayer _StarsBig;

public:  // ================== EFFECTS ==================
    Animation* _blastAnim;
    void spawnExplosion(const Vec2& pos);
    Animation* createBlastAnimation();
    void showScorePopup(const Vec2& position, int points);

public:  // ================== Formation / Waves ==================

    void startFormation();
    void spawnNextWave();



    Formation* _formation;
    Formation* _formation2;
    FormationManager* _formationManager;
    int _currentWave       = 0;
    const int TOTAL_WAVES  = 4;
    LevelPhase _levelPhase = LevelPhase::WAVES;

public:  // ================== Physics ==================
    bool onPhysicsContactBegin(const PhysicsContact& contact);
    bool isPlayer(Node* node);
    bool isPowerUp(Node* node);
    bool isEnemy(Node* n);
    bool isProjectile(Node* n);

public:  // ================== INPUT ==================//
    EventListenerTouchAllAtOnce* _touchListener;
    EventListenerKeyboard* _keyboardListener;

public:  // keyboard
    bool keyUp     = false;
    bool keyDown   = false;
    bool keyLeft   = false;
    bool keyRight  = false;
    bool keyEscape = false;

public:  // Joystick
    Layer* _joystick = nullptr;
    Vec2 _joystickDir;              // normalized direction
    float _joystickRadius = 50.0f;  // max distance stick can move from base
    std::map<int, Vec2> _activeTouches;
    Vec2 _targetPos;          // Where the player tapped
    bool _hasTarget = false;  // Is there an active target?
public:
    bool onTouchBegan(const std::vector<Touch*>& touches, Event* event);
    void onTouchMoved(const std::vector<Touch*>& touches, Event* event);
    void onTouchEnded(const std::vector<Touch*>& touches, Event* event);
    void onKeyPress(EventKeyboard::KeyCode keyCode, Event* event);
    void onKeyRelease(EventKeyboard::KeyCode keyCode, Event* event);

public:  // ================== UPDATE ==================
    void updateCleanup();
    void updateDifficulty(float dt);
    void updateProjectiles();
    void updateParallax(float dt);
    void updatePlayer(float dt);
    void updatePowerUps(float dt);
    void updateFiringTimer(float dt);

public:  // ================== Collision ==================
    void handleProjectileEnemyCollision(Node* a, Node* b);
    void handlePlayerPowerUpCollision(Node* playerNode, Node* powerupNode);

public:  // ================== POWERUP ==================
    PowerUp* _powerUp   = nullptr;
    float _powerUpTimer = 0.0f;
    Vec2 _powerUpPos;

public:
    void addLife();
    void spawnPowerUp(const Vec2& position, PowerUpType type);
    void resetPowerUpEffects();

public:  // ================== Combat ==================
    Vector<Projectiles*> _torpedos;
    float _fireRate                  = 0.25f;  // Fire every 0.25 seconds (adjust for feel)
    float _fireTimer                 = 0.0f;   // Accumulator
    FireMode _fireMode               = FireMode::NORMAL;
    float _fireCooldown              = 0.15f;
    float _planeMoveSpeed            = 500.0f;  // Pixels per second (tune this: 400-600 feels good)
    ProjectileStyle _projectileStyle = ProjectileStyle::NORMAL;

public:
    void fireTriple();
    void fireDouble();
    void fireProjectiles();
    void fireSingleBullet(const Vec2& position, float angleRad, ProjectileStyle style);
    void tryFire();
    void applyFireMode(FireMode mode, float duration);
    void fireBulletRain(int bulletCount, float spreadAngle);

public:  // ================== UI ==================
    Label* _gameOverLabel = nullptr;
    Label* _restartLabel  = nullptr;
    Layer* _uiLayer;
    Layer* _gameoverLayer;
    Label* _scoreLabel;
    Score* _scoreNode;
    Sprite* _instruction;
    Sprite* _readyLabel;
    Label* _EnterLabel;
    Vec2 _worldPos;

public:
    void addUi();
    void showGameOverUI();
    Vec2 _visibleSize;
    Vec2 _winSize;

public:                                         // ================== LIFETIME ==================
    Vector<Projectiles*> _projectilesToRemove;  // optional, if you want extra safety
    Vector<Node*> _nodesToRemove;

public:
    void queueNodeForRemoval(Node* n);
    void clearCurrentPowerUp();

public:  // ================== HELPERS ==================
    void addPlayer();
    void addTrees();
    void addScore(int delta);
    void updateLayer(_scrollLayer& layer, float dt);

    Vec2 getPlayerMuzzlePosition() const;

public:  // ================== Inspector ==================
          virtual void onEnter() override;
          virtual void onExit() override;
};
