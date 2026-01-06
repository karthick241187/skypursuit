#include "FormationManager.h"
#include "Formation.h"

FormationManager* FormationManager::create(Node* parentNode)
{
    auto mgr = new (std::nothrow) FormationManager();
    if (mgr && mgr->init())
    {
        mgr->autorelease();
        mgr->_parentNode = parentNode;
        return mgr;
    }
    delete mgr;
    return nullptr;
}

bool FormationManager::init()
{
    if (!Node::init())
        return false;

    // Optional: you can scheduleUpdate here if you want manager-level logic later
    // scheduleUpdate();

    return true;
}

void FormationManager::spawnWave(FormationPattern startPattern,
                                 FormationPattern finalPattern,
                                 float delaySeconds,
                                 int enemyCount,
                                 float stopXPercent,
                                 Vec2 customSpawnPos)
{
    this->unscheduleAllCallbacks();
    // 🔑 RESET STATE
    _currentWaveId++;   // 🔑 NEW WAVE ID
    _aliveEnemies = 0;  // 🔑 RESET FOR NEW WAVE
    _waveCleared  = false;


    // Use a unique key for each scheduled wave
    std::string key = "wave_" + std::to_string(_waveCounter++);

    this->scheduleOnce([this, startPattern, finalPattern, enemyCount, stopXPercent, customSpawnPos](float dt) {
        auto winSize = Director::getInstance()->getWinSize();

        // Create the formation with the START pattern
        auto formation = Formation::create(_parentNode, startPattern, this,_currentWaveId);
        if (!formation)
            return;
 
        // 🔑 SET ALIVE COUNT ONCE
        _aliveEnemies = formation->getEnemyCount();
      //  AXLOG("Wave spawned with %d enemies", _aliveEnemies);

        // 🔑 PUSH ONLY ONCE
        _activeFormations.pushBack(formation);
        Vec2 spawnPos = customSpawnPos;

        if (startPattern != finalPattern)
        {
            formation->setNextPattern(finalPattern);
            formation->_stopY    = winSize.height * stopXPercent;
            formation->_useStopX = false;

            if (spawnPos == Vec2::ZERO)
                spawnPos = Vec2(winSize.width * 0.5f, winSize.height + 200);
        }
        else
        {
            formation->_useStopX = false;

            if (spawnPos == Vec2::ZERO)
                spawnPos = Vec2(winSize.width * 0.5f, winSize.height * 0.7f);
        }
        formation->setAnchorPosition(spawnPos);

        // ✅ ENTRY DIRECTION — MUST BE HERE
        if (spawnPos.y > winSize.height)
            formation->_entryDir = EntryDirection::FROM_TOP;
        else if (spawnPos.y < 0)
            formation->_entryDir = EntryDirection::FROM_BOTTOM;
        else if (spawnPos.x > winSize.width)
            formation->_entryDir = EntryDirection::FROM_RIGHT;
        else if (spawnPos.x < 0)
            formation->_entryDir = EntryDirection::FROM_LEFT;
        else
            formation->_entryDir = EntryDirection::STATIC;

        _activeFormations.pushBack(formation);
    }, delaySeconds, key);
}

void FormationManager::clearAllFormations()
{
    for (auto formation : _activeFormations)
    {
        if (formation && formation->getParent())
        {
            formation->removeFromParent();
        }
    }
    _activeFormations.clear();
}

void FormationManager::onEnemyDestroyed(int enemyWaveId)
{  // 🔑 IGNORE OLD WAVES
    if (enemyWaveId != _currentWaveId)
        return;

    if (_waveCleared)
        return;

    _aliveEnemies--;
   // AXLOG("Enemy destroyed, remaining = %d", _aliveEnemies);

    if (_aliveEnemies <= 0)
    {
        _waveCleared  = true;
        _aliveEnemies = 0;

        AXLOG(">>> WAVE CLEARED");

        clearAllFormations();

        if (onWaveCleared)
            onWaveCleared();
    }
}
