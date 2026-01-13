// GameEnums.h
#pragma once

#include "axmol.h"
USING_NS_AX;

enum class PowerUpType
{
    SPREAD_FIRE,    
    TRIPLE_SHOT,
    RAPID_FIRE,
    DOUBLE_SHOT
};

// Also move other enums here later
enum class FireMode
{
    NORMAL,
    SPREAD,
    TRIPLE,
    DOUBLE,
    RAPID
};

enum class GameState
{
    INIT = 0,
    RUNNING,
    HIT,
    PAUSE,
    OVER,
    RESTARTING,
    LEVEL_COMPLETE,
    EXITING
};
enum class ProjectileStyle
{
    NORMAL,
    SPREAD,
    TRIPLE,
    DOUBLE,
    RAPID,
    BOSS
};
enum class EntryPhase
{
    RUSH,
    SETTLE,
    ACTIVE
};
enum class EntryDirection
{
    FROM_RIGHT,
    FROM_LEFT,
    FROM_TOP,
    FROM_BOTTOM,
    STATIC
};
enum class LevelPhase
{
    WAVES,
    BOSS,
    COMPLETE
};
enum class FormationPattern
{
    GRID,
    SNAKE,
    STAGGERED,
    LINE,
    V,
    CIRCLE,
    WAVE
};
