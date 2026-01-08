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
                                 float stopYPercent,  // where LINE waves stop (0.8 = 80% from left)
                                 Vec2 customSpawnPos)
{
    // 🔑 GUARD: Don't spawn if a wave is already active
    if (_isWaveActive)
    {
        AXLOG("⚠️ Wave already active, ignoring spawn request");
        return;
    }
    _isWaveActive = true;

    this->unscheduleAllCallbacks();
    // 🔑 RESET STATE
    _currentWaveId++;  // 🔑 NEW WAVE ID
    _waveCleared = false;

    // Use a unique key for each scheduled wave
    std::string key = "wave_" + std::to_string(_waveCounter++);

    this->scheduleOnce(
        [this, startPattern, finalPattern, enemyCount, stopXPercent, stopYPercent, customSpawnPos](float dt) {
        auto winSize = Director::getInstance()->getWinSize();

        // Create the formation with the START pattern
        auto formation = Formation::create(_parentNode, startPattern, this, _currentWaveId);
        if (!formation)
            return;

        _aliveEnemies = formation->getEnemyCount();
        _activeFormations.pushBack(formation);

        Vec2 spawnPos = customSpawnPos;
        if (startPattern != finalPattern)
        {
            formation->setNextPattern(finalPattern);
            formation->_stopFormationPosY  = winSize.height * stopXPercent;
            formation->_useHorizontalStopX = false;
            if (spawnPos == Vec2::ZERO)
                spawnPos = Vec2(winSize.width * 0.5f, winSize.height + 200);
        }
        else
        {
            formation->_useHorizontalStopX = false;
            if (spawnPos == Vec2::ZERO)
                spawnPos = Vec2(winSize.width * 0.5f, winSize.height * 0.7f);
        }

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

        // 2️⃣ STOP POSITIONS
        formation->_stopFormationPosX = winSize.width * stopXPercent;
        formation->_stopFormationPosY = winSize.height * stopYPercent;

        // 3️⃣ STOP AXIS (THIS WAS MISSING)
        formation->_useHorizontalStopX =
            (formation->_entryDir == EntryDirection::FROM_LEFT || formation->_entryDir == EntryDirection::FROM_RIGHT);

        // 4️⃣ PATTERN TRANSITION
        if (startPattern != finalPattern)

            formation->setNextPattern(finalPattern);
        // 5️⃣ POSITION + SLOT INIT

        formation->setAnchorPosition(spawnPos);
        formation->initializeSlotPositions();  // ← THIS LINE!

        formation->scheduleUpdate();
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
{
    // Ignore enemies from previous waves
    if (enemyWaveId != _currentWaveId)
        return;

    // Already cleared → do nothing
    if (_waveCleared)
        return;

    // Decrement FIRST
    _aliveEnemies--;

    AXLOG("Enemy destroyed, remaining = %d", _aliveEnemies);

    if (_aliveEnemies <= 0)
    {
        _waveCleared  = true;   // 🔑 set ONLY here
        _isWaveActive = false;  // 🔑 UNLOCK: Wave is complete, allow next spawn
        AXLOG("✅ Wave %d cleared! Ready for next wave.", _currentWaveId);

        if (onWaveCleared)
            onWaveCleared();
    }
}

void FormationManager::registerEnemies(int waveId, int count)
{
    if (waveId != _currentWaveId)
        return;

    _aliveEnemies = count;
}
