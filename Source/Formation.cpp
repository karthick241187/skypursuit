#include "Formation.h"
#include <cmath>
#include "FormationManager.h"

USING_NS_AX;
Formation* Formation::create(Node* parent, FormationPattern pattern, FormationManager* manager, int waveId)
{
    AXLOG("CREATE() pattern = %d", (int)pattern);

    auto f = new (std::nothrow) Formation();
    if (!f || !f->init())
    {
        delete f;
        return nullptr;
    }
    f->manager = manager;  // ✅ SET FIRST
    f->waveId  = waveId;   // 🔑 SET BEFORE ENEMIES

    f->autorelease();
    parent->addChild(f);

    f->_formationPos = f->getPosition();  // 🔑 initialize position

    f->_winSize = Director::getInstance()->getWinSize();

    // Default values
    int numEnemies    = 15;
    f->_rotationSpeed = 30.0f;
    f->_circleRadius  = std::min(f->_winSize.width, f->_winSize.height) * 0.35f;

    f->_inTransition = false;

    // Decide starting pattern and next pattern
    if (pattern == FormationPattern::LINE)
    {
        f->_pattern     = FormationPattern::LINE;
       // f->_nextPattern = FormationPattern::CIRCLE;  // LINE → CIRCLE transition
    }
    else
    {
        f->_pattern     = pattern;
        f->_nextPattern = pattern;  // No transition needed
    }

    f->applyPattern();
    // Create enemies SLOTS
    float delay = 0.0f;
    for (int i = 0; i < numEnemies; i++)
    {
        auto d              = Enemy_Drone::create();
        d->formationManager = f->manager;
        d->waveId           = f->waveId;
        parent->addChild(d, 15);

        Slot slot;
        slot.node = d;
        slot.node->retain();
        slot.inFormation = false;
        slot.index       = i;
        slot.phaseJitter = rand_minus1_1() * 0.2f;

        // 🔑 DON'T set position yet - will be set by initializeSlotPositions()
        slot.pos = Vec2::ZERO;  // Temporary placeholder

        // Set stagger delay
        if (f->_pattern == FormationPattern::LINE)
        {
            delay += 0.15f;  // One by one
        }
        else
        {
            delay += 0.02f;  // Quick spawn
        }

        slot.enterDelay = delay;
        f->_slots.push_back(slot);
    }
    f->manager->registerEnemies(waveId, numEnemies);

    // 🔑 Initialize formation state (position will be set by spawnWave)
    f->_formationPos       = Vec2::ZERO;  // Will be set by setAnchorPosition()
    f->_stopped            = false;
    f->_useHorizontalStopX = false;

    f->applyPattern();  // Calculate offsets only

    return f;
}
void Formation::update(float dt)
{
    _time += dt;
    float speed = 300.0f;
    // Horizontal movement
    if (!_stopped)
    {
        switch (_entryDir)
        {
        case EntryDirection::FROM_LEFT:
            _formationPos.x += speed * dt;
            break;

        case EntryDirection::FROM_RIGHT:
            _formationPos.x -= speed * dt;
            break;

        case EntryDirection::FROM_TOP:
            _formationPos.y -= speed * dt;
            break;

        case EntryDirection::FROM_BOTTOM:
            _formationPos.y += speed * dt;
            break;

        case EntryDirection::STATIC:
            _stopped = true;
            break;
        }
    }
    // 2️⃣ 🔑 STOP CHECK (THIS IS YOUR BLOCK)
    if (!_stopped)
    {
        if (_useHorizontalStopX)
        {
            if ((_entryDir == EntryDirection::FROM_LEFT && _formationPos.x >= _stopFormationPosX) ||
                (_entryDir == EntryDirection::FROM_RIGHT && _formationPos.x <= _stopFormationPosX))
            {
                _stopped = true;
            }
        }
        else
        {
            if ((_entryDir == EntryDirection::FROM_BOTTOM && _formationPos.y >= _stopFormationPosY) ||
                (_entryDir == EntryDirection::FROM_TOP && _formationPos.y <= _stopFormationPosY))
            {
                _stopped = true;
            }
        }
    }

    // 3️⃣ SNAP + CLAMP ONCE STOPPED
    if (_stopped)
    {
        if (_entryDir == EntryDirection::FROM_LEFT || _entryDir == EntryDirection::FROM_RIGHT)
            _formationPos.x = _stopFormationPosX;

        if (_entryDir == EntryDirection::FROM_TOP || _entryDir == EntryDirection::FROM_BOTTOM)
            _formationPos.y = _stopFormationPosY;

        auto winSize  = Director::getInstance()->getWinSize();
        Vec2 halfSize = getFormationHalfSize();

        _formationPos.x = clampf(_formationPos.x, halfSize.x, winSize.width - halfSize.x);
        _formationPos.y = clampf(_formationPos.y, halfSize.y, winSize.height - halfSize.y);
    }

    setPosition(_formationPos);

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
            _inTransition = true;
            setPattern(_nextPattern);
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

        if (_pattern == FormationPattern::CIRCLE)
        {
            // Your existing rotation...
            float angleRad = AX_DEGREES_TO_RADIANS(_time * _rotationSpeed);
            Vec2 rotVec    = Vec2::forAngle(angleRad);
            wavedOffset    = s.offset.rotate(rotVec);
            // OPTIONAL: Add circle breathing too!
            float pulseSpeed = 1.2f;
            float pulseAmp   = 0.25f;
            float pulse      = 1.0f + pulseAmp * sinf(_time * pulseSpeed);
            //    float angle      = i * angleStep + sinf(_time * 0.8f + i) * 10.0f;

            wavedOffset *= pulse;
        }

        // Use wavedOffset instead of rotatedOffset
        Vec2 target = getPosition() + wavedOffset;

        if (!s.inFormation)  // During entry/transition: Move towards target (straight for simplicity; could add bezier
                             // for more curve)
        {
            Vec2 dir = target - s.pos;
            if (dir.length() < 10.0f)
            {
                s.inFormation = true;
                s.pos         = target;
            }
            else
            {
                dir.normalize();
                s.pos += dir * 400 * dt;  // Speed / slow up for dynamic feel
            }
        }
        else
        {
            s.pos = target;
        }

     //   node->setPosition(s.pos);  // ✅ now ALWAYS safe
        auto enemy = static_cast<Enemy_Drone*>(node);
        node->setPosition(s.pos + enemy->getLocalOffset());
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
        float spaceY         = 90.0f;
        float lineSpacingX   = 120.0f;
        int half             = num / 2;  // 7 on top, 8 on bottom
        float formationWidth = (half - 1) * spaceY;
        Vec2 centerOffset(-formationWidth / 2, 0);

        for (int i = 0; i < num; i++)
        {
            int lineIndex    = i % half;
            float x          = lineIndex * spaceY;
            float y          = (i < half) ? -lineSpacingX / 2.0f : lineSpacingX / 2.0f;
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
        // Classic 5 columns × 3 rows = 15 enemies — tight block
        int cols     = 10;
        int rows     = 8;
        float spaceX = 80.0f;   // Horizontal spacing — tight but clear
        float spaceY = 100.0f;  // Vertical spacing — good height

        float width  = (cols - 1) * spaceX;
        float height = (rows - 1) * spaceY;
        Vec2 centerOffset(-width / 2, -height / 2);

        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (index >= num)
                    break;
                _slots[index].offset = Vec2(c * spaceX, r * spaceY) + centerOffset;
                index++;
            }
        }
    }
    else if (_pattern == FormationPattern::STAGGERED)
    {
        // Rule of thumb:More rows than columns in portrait
        int cols     = 5;
        int rows     = 10;
        float spaceX = 60.0f;
        float spaceY = 90.0f;

        float staggerOffset = spaceX * 0.5f;
        float width         = (cols - 1) * spaceX + staggerOffset;
        float height        = (rows - 1) * spaceY;
        Vec2 centerOffset(-width / 2, -height / 2);

        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (index >= num)
                    break;
                float x = c * spaceX;
                if (r % 2 == 1)  // Odd rows shifted
                    x += staggerOffset;

                _slots[index].offset = Vec2(x, r * spaceY) + centerOffset;
                index++;
            }
        }
    }
}
void Formation::setAnchorPosition(const Vec2& pos)
{
    // this is point whre formating leader is
    _formationPos = pos;

    _baseY = pos.y;
    setPosition(pos);
}
void Formation::setMovementLimits(bool useStopX, float stopX)
{
    _useHorizontalStopX = useStopX;
    _stopFormationPosX  = stopX;
    _stopped            = false;
}
void Formation::setNextPattern(FormationPattern next)
{
    _nextPattern = next;
}
Vec2 Formation::getFormationHalfSize()
{
    float maxX = 0, maxY = 0;
    for (auto& s : _slots)
    {
        maxX = std::max(maxX, std::abs(s.offset.x));
        maxY = std::max(maxY, std::abs(s.offset.y));
    }
    return Vec2(maxX, maxY);
}
// Add this method to Formation.cpp (after setAnchorPosition() method)

void Formation::initializeSlotPositions()
{
    // NOW _formationPos is set correctly by setAnchorPosition()
    // Position all enemies at their spawn location

    for (auto& slot : _slots)
    {
        if (_pattern == FormationPattern::LINE)
        {
            // LINE enemies spawn at the formation position (off-screen)
            slot.pos = _formationPos;
        }
        else
        {
            // Other patterns: small random offset around formation center
            slot.pos = _formationPos + Vec2(rand_minus1_1() * 80, rand_minus1_1() * 80);
        }

        // Set the actual node position immediately
        if (slot.node)
        {
            slot.node->setPosition(slot.pos);
        }
    }

    AXLOG("✅ Initialized %d enemy positions at formation (%.0f, %.0f)", (int)_slots.size(), _formationPos.x,
          _formationPos.y);
}
