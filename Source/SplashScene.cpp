#include "SplashScene.h"
#include "WelcomeScene.h"

bool SplashScene::init()
{
    if (!Scene::init())
    {
        return false;
    }

    auto visibleSize = _director->getVisibleSize();
    auto origin      = _director->getVisibleOrigin();

    auto splashscreen = Sprite::create("SplashScreen.png");
 
    splashscreen->setAnchorPoint(Vec2::ANCHOR_BOTTOM_LEFT);
 
    addChild(splashscreen);
    this->scheduleOnce(AX_SCHEDULE_SELECTOR(SplashScene::goToWelcomeScene), 3.0f);

    return true;
}

void SplashScene::update(float delta) {}

void SplashScene::goToWelcomeScene(float dt)
{
    auto welcomescene = utils::createInstance<WelcomeScene>();
    Director::getInstance()->replaceScene(TransitionFade::create(1.0f, welcomescene));
}
