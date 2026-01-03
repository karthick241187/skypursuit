#include "Formation.h"
#include <cmath>

USING_NS_AX;
Formation* Formation::create(Node* parent, FormationPattern pattern)
{
    AXLOG("CREATE() pattern = %d", (int)pattern);

    auto f = new (std::nothrow) Formation();
    if (!f || !f->init())
    {
        delete f;
        return nullptr;
    }

    f->autorelease();
    parent->addChild(f);

    f->_winSize = Director::getInstance()->getWinSize();

    // Default values
    int numEnemies    = 15;
    f->_rotationSpeed = 30.0f;
    f->_circleRadius  = f->_winSize.height * 0.25f;
    f->_stopX         = f->_winSize.width * 0.65f;
    f->_inTransition  = false;

    // Decide starting pattern and next pattern
    if (pattern == FormationPattern::LINE)
    {
        f->_pattern     = FormationPattern::LINE;
        f->_nextPattern = FormationPattern::CIRCLE;  // LINE → CIRCLE transition
    }
    else
    {
        f->_pattern     = pattern;
        f->_nextPattern = pattern;  // No transition needed
    }

    // Create enemies SLOTS
    float delay = 0.0f;
    for (int i = 0; i < numEnemies; i++)
    {
        auto d = Enemy_Drone::create();
        parent->addChild(d, 15);

        Slot slot;
        slot.node = d;
        slot.node->retain();
        slot.inFormation = false;

        slot.index  = i;
        float delay = 0.0f;

        if (f->_pattern == FormationPattern::LINE)
        {
            slot.pos = Vec2(f->_winSize.width + 100 + i * 30, f->_winSize.height / 2);
            delay += 0.08f;
        }
        else
        {
            slot.pos = f->getPosition() + Vec2(rand_minus1_1() * 80, rand_minus1_1() * 80);
            delay += 0.02f;  // or set to 0.0f for instant
        }

        slot.enterDelay = delay;
        slot.index      = i;

        f->_slots.push_back(slot);
    }

    // Set initial anchor position (can be overridden later)
    f->setAnchorPosition(Vec2(f->_winSize.width + 200, f->_winSize.height / 2));

    // Apply the correct offsets based on current pattern
    f->applyPattern();

    // For non-LINE patterns: start enemies close to their final positions
    if (f->_pattern != FormationPattern::LINE)
    {
        for (auto& slot : f->_slots)
        {
            // Optional: small random offset for "pop in" effect
            slot.pos         = f->getPosition() + slot.offset + Vec2(rand_minus1_1() * 50, rand_minus1_1() * 50);
            slot.inFormation = false;  // let them settle smoothly
        }
    }

    f->scheduleUpdate();
    return f;
}
void Formation::update(float dt)
{
    _time += dt;

    // Horizontal movement
    if (_useStopX && !_stopped)
    {
        float entrySpeed = 300.0f;

            _anchorPos.x -= entrySpeed * dt;  // what is going on here????????????

        if (_anchorPos.x <= _stopX)
        {
            _anchorPos.x = _stopX;
            _stopped     = true;
        }
    }

    // Vertical oscillation (NO DRIFT)
    float y = _baseY + std::sin(_time * _floatFrequency) * _floatAmplitude;
    setPosition(Vec2(_anchorPos.x, y));

    // Check for transition: if stopped and all in formation, switch pattern
    if (_stopped && !_inTransition)
    {
        bool allInFormation = true;
        for (const auto& s : _slots)
        {
            if (!s.inFormation)
            {
                allInFormation = false;
                break;
            }
        }
        if (allInFormation)
        {
            _inTransition = true;      // Prevent repeated triggers
            setPattern(_nextPattern);  // Triggers re-formation
        }
    }

    // Slot positioning stays the same
    for (auto it = _slots.begin(); it != _slots.end();)
    {
        Slot& s = *it;

        Node* node = s.node;

        // erasing the slot
        if (!node)
        {
            it = _slots.erase(it);
            continue;
        }

        if (!node->getParent())
        {
            node->release();  // 🔑 critical
            it = _slots.erase(it);
            continue;
        }
        // enterDelay handling
        if (s.enterDelay > 0)
        {
            s.enterDelay -= dt;
            ++it;
            continue;
        }

        Vec2 rotatedOffset = s.offset;
        Vec2 wavedOffset   = s.offset;  // Start with base

        if (_pattern == FormationPattern::LINE)
        {
            // DYNAMIC SINE WAVE: Continuous undulation!
            float waveSpeed       = 0.6f;   // Cycles per second (1.5-2.5)
            float waveAmp         = 50.0f;  // _winSize.height * 0.08f;  // Up/down distance (70-120)
            float phaseMultiplier = 0.35f;

            float phaseOffset = s.index * phaseMultiplier;  // Ripple phase per enemy (0.5-0.9)
            float waveY       = sinf(_time * waveSpeed * M_PI * 2.0f + phaseOffset) * waveAmp;
            wavedOffset.y += waveY;
        }

        else if (_pattern == FormationPattern::CIRCLE)
        {
            // Your existing rotation...
            float angleRad = AX_DEGREES_TO_RADIANS(_time * _rotationSpeed);
            Vec2 rotVec    = Vec2::forAngle(angleRad);
            wavedOffset    = s.offset.rotate(rotVec);
            // OPTIONAL: Add circle breathing too!
            float pulseSpeed = 1.2f;
            float pulseAmp   = 0.25f;
            float pulse      = 1.0f + pulseAmp * sinf(_time * pulseSpeed);
            wavedOffset *= pulse;
        }

        // Use wavedOffset instead of rotatedOffset
        Vec2 target = getPosition() + wavedOffset;

        if (!s.inFormation)  // During entry/transition: Move towards target (straight for simplicity; could add bezier
                             // for more curve)
        {
            Vec2 dir = target - s.pos;
            if (dir.length() < 5.0f)
            {
                s.inFormation = true;
                s.pos         = target;
            }
            else
            {
                dir.normalize();
                s.pos += dir * 150 * dt;  // Speed / slow up for dynamic feel
            }
        }
        else
        {
            s.pos = target;
        }

        node->setPosition(s.pos);  // ✅ now ALWAYS safe
        ++it;
    }
}
void Formation::setPattern(FormationPattern pattern)
{
    if (_pattern == pattern)
        return;  // avoid redundant work
    _pattern = pattern;
    applyPattern();

    // 🔑 FORCE RE-FORMATION
    for (auto& s : _slots)
    {
        s.inFormation = false;
    }
}
void Formation::applyPattern()
{
    int num = _slots.size();
    if (num == 0)
        return;

    if (_pattern == FormationPattern::LINE)
    {
        // Two parallel horizontal lines (7 + 8 enemies)
        float spaceX         = 90.0f;
        float lineSpacingY   = 200.0f;
        int half             = num / 2;  // 7 on top, 8 on bottom
        float formationWidth = (half - 1) * spaceX;
        Vec2 centerOffset(-formationWidth / 2, 0);

        for (int i = 0; i < num; i++)
        {
            int lineIndex    = i % half;
            float x          = lineIndex * spaceX;
            float y          = (i < half) ? -lineSpacingY / 2.0f : lineSpacingY / 2.0f;
            _slots[i].offset = Vec2(x, y) + centerOffset;
        }
    }
    else if (_pattern == FormationPattern::CIRCLE)
    {
        float angleStep = 360.0f / num;
        for (int i = 0; i < num; i++)
        {
            float angle  = i * angleStep;
            float radius = _circleRadius;
            _slots[i].offset =
                Vec2(radius * cosf(AX_DEGREES_TO_RADIANS(angle)), radius * sinf(AX_DEGREES_TO_RADIANS(angle)));
        }
    }
    else if (_pattern == FormationPattern::GRID)
    {
        // Classic 5×3 grid (15 enemies)
        int cols     = 5;
        int rows     = 3;
        float spaceX = 80.0f;
        float spaceY = 90.0f;

        float width  = (cols - 1) * spaceX;
        float height = (rows - 1) * spaceY;
        Vec2 centerOffset(-width / 2, -height / 2);

        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (index >= num)
                    return;
                _slots[index].offset = Vec2(c * spaceX, r * spaceY) + centerOffset;
                index++;
            }
        }
    }
    else if (_pattern == FormationPattern::STAGGERED)  // or SNAKE
    {
        // Staggered rows (like bricks or snake)
        int cols     = 5;
        int rows     = 3;
        float spaceX = 80.0f;
        float spaceY = 90.0f;

        float width  = (cols - 1) * spaceX + spaceX * 0.5f;  // Extra half for stagger
        float height = (rows - 1) * spaceY;
        Vec2 centerOffset(-width / 2, -height / 2);

        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (index >= num)
                    return;
                float x = c * spaceX;
                if (r % 2 == 1)  // Odd rows shifted right
                    x += spaceX * 0.5f;
                _slots[index].offset = Vec2(x, r * spaceY) + centerOffset;
                index++;
            }
        }
    }
}
void Formation::setAnchorPosition(const Vec2& pos)
{
    // this is point whre formating leader is
    _anchorPos = pos;

    _baseY = pos.y;
    setPosition(pos);
}
void Formation::setMovementLimits(bool useStopX, float stopX)
{
    _useStopX = useStopX;
    _stopX    = stopX;
    _stopped  = false;
}
void Formation::setNextPattern(FormationPattern next)
{
    _nextPattern = next;
}
