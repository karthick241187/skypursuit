#pragma once

#include "axmol.h"

USING_NS_AX;

class SplashScene : public Scene

{
public:
     bool init() override;
    void update(float delta) override;

private:

    void goToWelcomeScene(float dt);
};
