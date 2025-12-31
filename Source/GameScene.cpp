#include "GameScene.h"
#include "Formation.h"

bool GameScene::init()
{
    if (!Scene::init())
        return false;
    auto winSize = Director::getInstance()->getWinSize();

    // Debug background so you see something
    auto bg = LayerColor::create(Color4B(20, 20, 20, 255));
    addChild(bg);
    auto spritecache = SpriteFrameCache::getInstance();
    spritecache->addSpriteFramesWithFile("Plane.plist");
 
    _formation = Formation::create(this,  FormationPattern::SNAKE);
    
        _formation->_useStopX = false;
    _formation->setAnchorPosition(Vec2(800.0f,400.0f));
    //    // free flying formation
    //_formation->setMovementLimits(false);

    //    // classic shooter stop
    //_formation->setMovementLimits(true, winSize.width * 0.65f);

 
    // 🔑 ADD THIS
    auto listener          = EventListenerKeyboard::create();
    listener->onKeyPressed = AX_CALLBACK_2(GameScene::onKeyPressed, this);
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

    return true;
}
bool GameScene::onKeyPressed(EventKeyboard::KeyCode keyCode, Event*)
{
    if (!_formation)
        return false;

    if (keyCode == EventKeyboard::KeyCode::KEY_1)
        _formation->setPattern(FormationPattern::GRID);

    if (keyCode == EventKeyboard::KeyCode::KEY_2)
        _formation->setPattern(FormationPattern::STAGGERED);

    return true;
}
