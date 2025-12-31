#pragma once
#include "axmol.h"
#include <vector>
#include "Enemy_Drone.h"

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

class Formation : public ax::Node
{
public:
    static Formation* create(ax::Node* parent, FormationPattern pattern);

    virtual void update(float dt) override;
    void setPattern(FormationPattern pattern);
    void applyPattern();
    void setAnchorPosition(const Vec2& pos);
    void setMovementLimits(bool useStopX, float stopX = 0.0f);

public:
    float _baseY = 0.0f;
    Vec2 _anchorPos;
    bool _useStopX = true;

private:
    FormationPattern _pattern = FormationPattern::GRID;
    float _time               = 0.0f;
    float _stopX              = 0.0f;
    bool _stopped             = false;

    struct Slot
    {
        ax::Node* node;
        ax::Vec2 offset;  // final position in formation
        ax::Vec2 pos;     // current world position
        bool inFormation = false;
        float enterDelay;
    };
    std::vector<Slot> _slots;

private:
    float _floatFrequency = 1.5f;
    float _floatAmplitude = 80.0f;
};
