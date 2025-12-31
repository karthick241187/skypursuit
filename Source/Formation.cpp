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

    f->_pattern = pattern;

    // ---- SHARED VALUES (IMPORTANT) ----
    // count for enemis to spawn in
    int rows = 10;
    int cols = 3;
    // float space  = 60; fixed space

    float spaceX = 80;  // adpatice spacing
    float spaceY = 50;

    auto winSize = Director::getInstance()->getWinSize();
    float delay  = 0.0f;

    f->_stopX = winSize.width * 0.65f;  // 65% from left side

    float formationWidth  = (cols - 1) * spaceX;
    float formationHeight = (rows - 1) * spaceY;
    Vec2 centerOffset(-formationWidth / 2, -formationHeight / 2);
    // ----------------------------------
    if (f->_pattern == FormationPattern::GRID)
    {
        AXLOG("ENTER GRID");

        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                Node* n = nullptr;

                auto d = Enemy_Drone::create();
                parent->addChild(d, 15);
                n = d;

                Slot slot;
                slot.node = n;
                slot.node->retain();  // 🔑 IMPORTANT

                slot.offset = Vec2(c * spaceX, r * spaceY) + centerOffset;

                // Start off-screen to the right at random Y
                slot.pos         = Vec2(winSize.width + 100, rand() % (int)winSize.height);
                slot.inFormation = false;
                slot.enterDelay  = delay;

                delay += 0.15f;  // stagger entry

                f->_slots.push_back(slot);
            }
        }
    }
    else if (f->_pattern == FormationPattern::STAGGERED)
    {
        AXLOG("ENTER SNAKE");

        int length = rows * cols;

        for (int i = 0; i < length; i++)
        {
            int row = i / cols;
            int col = i % cols;

            if (row % 2 == 1)
                col = cols - 1 - col;

            Node* n = nullptr;

            auto d = Enemy_Drone::create();
            parent->addChild(d, 15);
            n = d;
            Slot slot;
            slot.node = n;
            slot.node->retain();  // 🔥 YOU MISSED THIS LINE
            slot.offset = Vec2(col * spaceX, row * spaceY) + centerOffset;
            if (row % 2 == 1)
            {
                slot.offset.x += spaceX * 0.5f;
            }
            slot.pos         = Vec2(winSize.width + 100, 100 + rand() % (int)(winSize.height - 200));
            slot.inFormation = false;
            slot.enterDelay  = delay;

            delay += 0.08f;  // snake feels better faster

            f->_slots.push_back(slot);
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
        _anchorPos.x -= 300 * dt;  // what is going on here????????????

        if (_anchorPos.x <= _stopX)
        {
            _anchorPos.x = _stopX;
            _stopped     = true;
        }
    }
    // Vertical oscillation (NO DRIFT)
    float y = _baseY + std::sin(_time * _floatFrequency) * _floatAmplitude;
    setPosition(Vec2(_anchorPos.x, y));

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

        if (s.enterDelay > 0)
        {
            s.enterDelay -= dt;
            ++it;
            continue;
        }

        Vec2 target = getPosition() + s.offset;

        if (!s.inFormation)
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
                s.pos += dir * 500 * dt;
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
    int rows = 8;
    int cols = 3;

    float spaceX = 50;
    float spaceY = 50;

    float formationWidth  = (cols - 1) * spaceX;
    float formationHeight = (rows - 1) * spaceY;
    Vec2 centerOffset(-formationWidth / 2, -formationHeight / 2);

    if (_pattern == FormationPattern::GRID)
    {
        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (index >= _slots.size())
                    return;

                _slots[index].offset = Vec2(c * spaceX, r * spaceY) + centerOffset;
                index++;
            }
        }
    }
    else if (_pattern == FormationPattern::SNAKE)
    {
        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                if (index >= _slots.size())
                    return;

                Vec2 offset(c * spaceX, r * spaceY);
                if (r % 2 == 1)
                    offset.x += spaceX * 0.5f;

                _slots[index].offset = offset + centerOffset;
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
