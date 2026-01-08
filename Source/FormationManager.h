#pragma once
#include "axmol.h"

#include "GameEnums.h"  // ✅ FormationPattern visible
USING_NS_AX;

class Formation;  // ✅ forward declaration

class FormationManager : public Node
{
public:
    static FormationManager* create(Node* parentNode);  // parentNode is usually your WorldScene or game layer

    bool init() override;
    // Main function to spawn a wave
    void spawnWave(FormationPattern startPattern,
                   FormationPattern finalPattern,  // if same as startPattern → no transition
                   float delaySeconds  = 0.0f,     // delay before this wave appears
                   int enemyCount      = 15,       // optional: override default 15
                   float stopXPercent  = 0.8f,     // where LINE waves stop (0.8 = 80% from left)
                   float stopYPercent  = 0.8f,     //  
                   Vec2 customSpawnPos = Vec2::ZERO);

    void clearAllFormations();
    std::function<void()> onWaveCleared;  // callback like event dispatcher delegate
    void onEnemyDestroyed(int enemyWaveId);
    void registerEnemies(int waveId, int count);

public:
    int _currentWaveId = 0;
    int _aliveEnemies  = 0;
    bool _waveCleared  = false;
    bool _isWaveActive = false;  // 🔑 NEW: Prevents overlapping waves

private:
    Node* _parentNode = nullptr;  // where Formation and enemies are added
    Vector<Formation*> _activeFormations;
    int _waveCounter = 0;
};
