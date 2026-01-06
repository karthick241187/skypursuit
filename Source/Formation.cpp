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

    f->_winSize = Director::getInstance()->getWinSize();

    // Default values
    int numEnemies    = 15;
    f->_rotationSpeed = 30.0f;
    f->_circleRadius  = std::min(f->_winSize.width, f->_winSize.height) * 0.35f;

    f->_stopX = f->_winSize.width * 0.65f;
    f->_stopY = f->_winSize.height * 0.7f;

    f->_inTransition = false;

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
        auto d              = Enemy_Drone::create();
        d->formationManager = f->manager;  // 🔑 hook enemy → manager
        d->waveId           = f->waveId;   // 🔑 TAG ENEMY

        parent->addChild(d, 15);

        Slot slot;
        slot.node = d;
        slot.node->retain();
        slot.inFormation = false;
        slot.index       = i;
        slot.phaseJitter = rand_minus1_1() * 0.2f;  // ✅ ONCE

        if (f->_pattern == FormationPattern::LINE)
        {
            // MOB: Spaced trail with chaos
            slot.pos = Vec2(f->_winSize.width + 100 + i * 70, f->_winSize.height / 2 + rand_minus1_1() * 40);
            delay +=
                0.15f;  // One by one                                    // ← Longer stagger = clear "one by one" feel
        }
        else
        {
            slot.pos = f->getPosition() + Vec2(rand_minus1_1() * 80, rand_minus1_1() * 80);
            delay += 0.02f;
        }

        slot.enterDelay = delay;
        slot.index      = i;

        f->_slots.push_back(slot);
    }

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
    // Set initial anchor position (can be overridden later)
    f->setAnchorPosition(Vec2(f->_winSize.width * 0.5f, f->_winSize.height + 200));
    // Apply the correct offsets based on current pattern
    f->applyPattern();
    f->scheduleUpdate();
    return f;
}
void Formation::update(float dt)
{
    _time += dt;

    // Horizontal movement
    {
        float speed = 300.0f;

        switch (_entryDir)
        {
        case EntryDirection::FROM_RIGHT:
            _anchorPos.x -= speed * dt;
            if (_anchorPos.x <= _stopX)
                _stopped = true;
            break;

        case EntryDirection::FROM_LEFT:
            _anchorPos.x += speed * dt;
            if (_anchorPos.x >= _stopX)
                _stopped = true;
            break;

        case EntryDirection::FROM_TOP:
            _anchorPos.y -= speed * dt;
            if (_anchorPos.y <= _stopY)
                _stopped = true;
            break;

        case EntryDirection::FROM_BOTTOM:
            _anchorPos.y += speed * dt;
            if (_anchorPos.y >= _stopY)
                _stopped = true;
            break;

        case EntryDirection::STATIC:
            _stopped = true;
            break;
        }

        if (_stopped)
        {
            if (_entryDir == EntryDirection::FROM_RIGHT || _entryDir == EntryDirection::FROM_LEFT)
                _anchorPos.x = _stopX;

            if (_entryDir == EntryDirection::FROM_TOP || _entryDir == EntryDirection::FROM_BOTTOM)
                _anchorPos.y = _stopY;

            // 3️⃣ CLAMP AFTER STOP
            auto winSize  = Director::getInstance()->getWinSize();
            Vec2 halfSize = getFormationHalfSize();

            _anchorPos.x = clampf(_anchorPos.x, halfSize.x, winSize.width - halfSize.x);

            _anchorPos.y = clampf(_anchorPos.y, halfSize.y, winSize.height - halfSize.y);
        }
    }

    setPosition(_anchorPos);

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
        float spaceX = 35.0f;   // Horizontal spacing — tight but clear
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
