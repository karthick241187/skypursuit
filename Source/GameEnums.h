// GameEnums.h
#pragma once

#include "axmol.h"
USING_NS_AX;

enum class PowerUpType
{
    SPREAD_FIRE,
    SHIELD,
    SPEED_BOOST,
    EXTRA_LIFE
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
    RESTARTING
};
