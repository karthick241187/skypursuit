//
// Created by oscar on 3/13/2024.
//

#include "Score.h"

Score* Score::create()
{
    Score* score = new (std::nothrow) Score();
    if (score && score->init())
    {
        score->autorelease();
        return score;
    }
    AX_SAFE_DELETE(score);
    return nullptr;
}

bool Score::init()
{
    if (!Node::init())
        return false;

    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin      = Director::getInstance()->getVisibleOrigin();
    _score           = 0;

    // Current Score Label (top center)
    _scoreLabel = Label::createWithBMFont("font.fnt", "0");
    _scoreLabel->setPosition(Vec2(visibleSize.width / 2 + origin.x, visibleSize.height * 0.92f + origin.y));
    _scoreLabel->setScale(1.2f);  // Make it stand out
    addChild(_scoreLabel);

    // Optional: High Score Label (top left or right)
    int savedTop = UserDefault::getInstance()->getIntegerForKey("topScore", 0);
    char buf[32];
    snprintf(buf, sizeof(buf), "Best: %d", savedTop);
    _highScoreLabel = Label::createWithBMFont("font.fnt", buf);
    _highScoreLabel->setPosition(Vec2(visibleSize.width * 0.15f + origin.x, visibleSize.height * 0.92f + origin.y));
    _highScoreLabel->setAnchorPoint(Vec2(0, 0.5f));
    _highScoreLabel->setScale(0.9f);
    _highScoreLabel->setColor(Color3B::YELLOW);
    addChild(_highScoreLabel);

    return true;
}

void Score::addScore(int points)
{
    _score += points;
    char scoreStr[12];
    sprintf(scoreStr, "%d", _score);
    _scoreLabel->setString(scoreStr);
}

void Score::reset()
{
    _score = 0;
    _scoreLabel->setString("0");
}

int Score::getTopScore() const
{
    return UserDefault::getInstance()->getIntegerForKey("topScore", 0);
}

void Score::updateAndSaveTopScore()
{
    int currentTop = getTopScore();
    if (_score > currentTop)
    {
        UserDefault::getInstance()->setIntegerForKey("topScore", _score);
        UserDefault::getInstance()->flush();

        // Update high score label immediately
        char buf[32];
        snprintf(buf, sizeof(buf), "Best: %d", _score);
        if (_highScoreLabel)
            _highScoreLabel->setString(buf);

        AXLOG("NEW HIGH SCORE: %d", _score);
    }
}

void Score::showHighScoreLabel(bool show)
{
    if (_highScoreLabel)
        _highScoreLabel->setVisible(show);
}
