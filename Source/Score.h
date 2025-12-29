//
// Created by oscar on 3/13/2024.
//

#ifndef FLAPPYBIRD_SCORE_H
#define FLAPPYBIRD_SCORE_H


#include "axmol.h"

USING_NS_AX;

class Score: public Node
{
public:
    static Score* create();
    bool init() override;
    void addScore(int points = 1);
    void reset();
   
 int getScore() const { return _score; }
    int getTopScore()const;
    void updateAndSaveTopScore();
    void showHighScoreLabel(bool show = true);// Call this when game ends or anytime
    //AX_CONSTRUCTOR_ACCESS:
    //        Score();
    //~Score();
private:
    int _score;
    Label* _scoreLabel;
    Label* _highScoreLabel = nullptr;   // Optional second label
};


#endif //FLAPPYBIRD_SCORE_H
