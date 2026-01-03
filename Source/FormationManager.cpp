 
#include "FormationManager.h"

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
                                 float stopXPercent)
{
    // Use a unique key for each scheduled wave
    std::string key = "wave_" + std::to_string(_waveCounter++);

    this->scheduleOnce([this, startPattern, finalPattern, enemyCount, stopXPercent](float dt) {
        auto winSize = Director::getInstance()->getWinSize();

        // Create the formation with the START pattern
        auto formation = Formation::create(_parentNode, startPattern);

        if (formation)
        {
            // If we want a transition (e.g. LINE → CIRCLE or LINE → GRID)
            if (startPattern != finalPattern)
            {
                formation->setNextPattern(finalPattern);
                formation->_useStopX = true; // stoping in x axis for  avoing getting close to player!!!!!!!!!!!!!!!!!!!!!!!!!!!
                formation->_stopX    = winSize.width * stopXPercent;
                formation->setAnchorPosition(Vec2(winSize.width , winSize.height * 0.5f)); //achro position for x 
            }
            else
            {
                // No movement/transition needed — already in final form
                formation->_useStopX = false;
                // Place it nicely on screen
                formation->setAnchorPosition(Vec2(winSize.width * 0.65f, winSize.height * 0.5f));
            }

            // Optional: override enemy count if needed (you'd need to modify Formation::create to accept it)
            // Currently fixed at 15 — easy to add later if you want variable sizes

            _activeFormations.pushBack(formation);
        }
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
