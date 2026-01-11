#ifndef FLAPPYBIRD_SETTINGS_H
#define FLAPPYBIRD_SETTINGS_H


//Trees
#    define TREE_COUNT 20

// Enemy spawn + behavior 
#define SPAWN_HORIZONTAL_OFFSET (200)
#define SPAWN_TOP_LIMIT         40
#define SPAWN_BOTTOM_LIMIT      40

#define ENEMY_MOVE_SPEED        250.0f
//#define _maxEnemies             15

// Player movement
#define PLAYER_MOVE_SPEED 100

//Prjectile
#define PROJECTILE_TAG 999
#   define PROJECTILE_SPEED 400.0f
#   define BOSS_PROJECTILE_SPEED  700.0F

#   define SCORE_INCREMENT 10


/*
 * Physics collision bit and mask
 */
#define PLAYER_BIT 1
#define BOSS_BIT 2
#define ENEMY_BIT  4
#define POWERUP_BIT   8
#define PROJECTILE_BIT 16
#define ENEMY_PROJECTILE_BIT 32

#endif  // FLAPPYBIRD_SETTINGS_H

