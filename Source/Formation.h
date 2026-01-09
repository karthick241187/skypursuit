#pragma once
#include "axmol.h"
#include <vector>
#include "Enemy_Drone.h"
#include "GameEnums.h"

class FormationManager;

class Formation : public ax::Node
{
public:
    static Formation* create(ax::Node* parent, FormationPattern pattern, FormationManager* manager, int waveId);
     FormationManager* manager = nullptr;
    int getEnemyCount() const { return (int)_slots.size(); }
    int waveId = -1;
    virtual void update(float dt) override;
    void setPattern(FormationPattern pattern);
    void applyPattern();
    void setAnchorPosition(const Vec2& pos);
    void setMovementLimits(bool useStopX, float stopX = 0.0f);
    void setNextPattern(FormationPattern next);  // New setter
    Vec2 getFormationHalfSize();
     void initializeSlotPositions();
 
public:
    EntryDirection _entryDir = EntryDirection::FROM_RIGHT;

    float _baseY = 0.0f;
    Vec2 _formationPos;
    bool _useHorizontalStopX = true;
    float _stopFormationPosX  = 0.0f;
    float _stopFormationPosY = 0.0f;

    float _rotationSpeed;  // For swirling in CIRCLE
    float _circleRadius;   // Radius for CIRCLE pattern
    Vec2 _winSize;
    FormationPattern _nextPattern;  // To queue the next pattern
    bool _inTransition;             // Flag to detect when to change
    EntryPhase _entryPhase = EntryPhase::RUSH;
    float _settleTimer     = 0.0f;

private:
    FormationPattern _pattern = FormationPattern::GRID;
    float _time               = 0.0f;
    bool _stopped             = false;

private:  // for line and circle
private:  // struct
    struct Slot
    {
        ax::Node* node = nullptr;
        ax::Vec2 offset;  // final position in formation
        ax::Vec2 pos;     // current world position
        bool inFormation  = false;
        float enterDelay  = 0.0f;
        int index         = 0;  // ← NEW: For per-enemy wave phase
        float phaseJitter = 0.0f;
    };

private:  // vector
    std::vector<Slot> _slots;

private:
    float _floatFrequency = 1.5f;
    float _floatAmplitude = 80.0f;
};
