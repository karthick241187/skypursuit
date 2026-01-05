#include "WelcomeScene.h"
#include "ui/axmol-ui.h"
#include "audio/AudioEngine.h"
#include "WorldScene.h"
#include "Inspector/Inspector.h"
#include "imgui/ImGuiPresenter.h"
USING_NS_AX;

// float speed     = 2.0f;
// float amplitude = 10.0f;  // how much it moves up and down
// float frequency = 2.0f;   // how fast it oscillates

bool WelcomeScene::init()
{
    AXLOG("Welcome Scene initialised*******************************");

    if (!Scene::init())
        return false;

    _visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin  = Director::getInstance()->getVisibleOrigin();

    auto spritecache = SpriteFrameCache::getInstance();
    spritecache->addSpriteFramesWithFile("Plane.plist");
    _MenuMusicID = AudioEngine::play2d("WelcomeScreen_Theme.mp3", true);  // true = loop
    AudioEngine::setVolume(_MenuMusicID, 0.5f);

    // Add background

    auto sky_color_top = Sprite::createWithSpriteFrameName("sky_color_top.png");
    sky_color_top->setAnchorPoint(Vec2(0.5f, 0));  // bottom cente
    sky_color_top->setPosition(Vec2(_visibleSize.width / 2 + origin.x, origin.y));
    // Calculate scale to fill width and height
    float scaleX = _visibleSize.width / sky_color_top->getContentSize().width;
    float scaleY = _visibleSize.height / sky_color_top->getContentSize().height;
    sky_color_top->setScale(scaleX, scaleY);
    addChild(sky_color_top);  // topmost layer

    auto midground_cloud = Sprite::createWithSpriteFrameName("background_1.png");
    midground_cloud->setAnchorPoint(Vec2(0.5f, 0));  // bottom cente
    midground_cloud->setPosition(Vec2(_visibleSize.width / 2 + origin.x, origin.y));
    addChild(midground_cloud);  // topmost layer

    auto foreground_mountains = Sprite::createWithSpriteFrameName("background_2.png");
    foreground_mountains->setAnchorPoint(Vec2(0.5f, 0));  // bottom cente
    foreground_mountains->setPosition(Vec2(_visibleSize.width / 2 + origin.x, origin.y));
    addChild(foreground_mountains);  // topmost layer
    addTrees();
    auto midground_mountains = Sprite::createWithSpriteFrameName("background_3.png");
    midground_mountains->setAnchorPoint(Vec2(0.5f, 0));
    midground_mountains->setPosition(Vec2(_visibleSize.width / 2 + origin.x, origin.y));
    addChild(midground_mountains);

    auto farground_mountains = Sprite::createWithSpriteFrameName("background_4.png");
    farground_mountains->setAnchorPoint(Vec2(0.5f, 0));
    farground_mountains->setPosition(Vec2(_visibleSize.width / 2 + origin.x, origin.y));
    addChild(farground_mountains);

    _ground[0] = Sprite::createWithSpriteFrameName("background_1.png");
    _ground[1] = Sprite::createWithSpriteFrameName("background_1.png");

    // auto groundSize = _ground[0]->getContentSize();

    _ground[0]->setAnchorPoint(Point::ZERO);
    _ground[1]->setAnchorPoint(Point::ZERO);

    _ground[0]->setPosition(Vec2(origin.x, 0));
    _ground[1]->setPosition(Vec2(origin.x, _visibleSize.height));

    addChild(_ground[0], 4);
    addChild(_ground[1], 4);

    // Create play button

    keylistener();

    createmenu();

    // Touch Listener

    // Add Touch Listener to start game on tap
    auto touchListener = EventListenerTouchOneByOne::create();
    touchListener->setSwallowTouches(true);
    touchListener->onTouchBegan = [this](Touch* touch, Event* event) -> bool {
        // Any tap starts the game
        sceneTransition();
        return true;
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(touchListener, this);

    scheduleUpdate();
    return true;
}

void WelcomeScene::scrollGround()
{
    float groundHeight = _ground[0]->getContentSize().height;

    for (int i = 0; i < 2; i++)
    {
        _ground[i]->setPositionY(_ground[i]->getPositionY() - 20.0f);

        if (_ground[i]->getPositionY() < -groundHeight)
            _ground[i]->setPositionY(_ground[i]->getPositionY() + 2 * groundHeight);
    }
}

void WelcomeScene::update(float delta)
{
    scrollGround();
}

void WelcomeScene::addTrees()
{
    int numTrees = TREE_COUNT;

    //   // Loop to create multiple trees
    for (int i = 0; i < numTrees; ++i)
    {
        // Create a new tree sprite
        auto tree = Sprite::createWithSpriteFrameName("tree.png");

        // Randomize or set position
        // Random x and y positions
        float x = RandomHelper::random_real(50.0f, _visibleSize.width - 50.0f);
        float y = RandomHelper::random_real(10.0f, _visibleSize.height * 0.4f);

        tree->setPosition(Vec2(x, y));

        // Set scale
        tree->setScale(0.7f);

        // Add to scene/layer
        this->addChild(tree);
    }
}

void WelcomeScene::keylistener()
{
    // Create KeyBoardListeners
    _keyboardListener               = EventListenerKeyboard::create();
    _keyboardListener->onKeyPressed = AX_CALLBACK_2(WelcomeScene::onKeyPress, this);
    //   _keyboardListener->onKeyReleased = AX_CALLBACK_2(WorldScene::onKeyRelease, this);
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(_keyboardListener, this);
}

void WelcomeScene::onKeyPress(EventKeyboard::KeyCode keyCode, Event* event)
{
    switch (keyCode)
    {
    case EventKeyboard::KeyCode::KEY_ENTER:
        sceneTransition();

        break;
    case EventKeyboard::KeyCode::KEY_ESCAPE:
    {
        keyEscape = true;
        keypressEvents(keyEscape);
        break;
    }
    default:
        break;
    }

    AXLOG("Key with keycode %d pressed", keyCode);
}

void WelcomeScene::sceneTransition()
{
    TransitionScene* transition = TransitionFade::create(0.75f, WorldScene::create());
    Director::getInstance()->replaceScene(transition);
    AudioEngine::stop(_MenuMusicID);
    AudioEngine::play2d("sfx_swooshing.wav");
}

void WelcomeScene::keypressEvents(bool keyEscape)
{
    if (keyEscape)
    {
        Director::getInstance()->end();
    }
}

void WelcomeScene::createmenu()
{
    // Full game background
    auto bgSky = Sprite::createWithSpriteFrameName("sky_color_top.png");
    bgSky->setAnchorPoint(Vec2(0.5f, 0));

    float scaleX = _visibleSize.width / bgSky->getContentSize().width;
    float scaleY = _visibleSize.height / bgSky->getContentSize().height;
    bgSky->setScaleX(scaleX);
    bgSky->setScaleY(scaleY);
    addChild(bgSky, -10);

    // Title
    auto titleLabel = Label::createWithTTF("Sky Pursuit", "fonts/Freedom.ttf", 90);
    titleLabel->setPosition(Vec2(_visibleSize.width / 2, _visibleSize.height * 0.85f));
    titleLabel->setColor(Color3B(255, 200, 50));
    titleLabel->enableOutline(Color4B::BLACK, 5);
    titleLabel->enableShadow(Color4B(0, 0, 0, 150), Size(6, -6));
    addChild(titleLabel, 10);

    titleLabel->setScale(0.0f);
    titleLabel->runAction(
        Sequence::create(EaseBackOut::create(ScaleTo::create(0.6f, 1.2f)), ScaleTo::create(0.2f, 1.0f), nullptr));

    // === IMPORTANT: Create the player plane FIRST ===
    _playerPlane = Player_entity::create();
    _playerPlane->setScale(0.5f);
    _playerPlane->idle();
    addChild(_playerPlane, 5);
    _playerPlane->setPosition(Vec2(_visibleSize.width * 0.5f, -200));

    // === THEN define the button helper ===
    auto createCleanButton = [&](const std::string& text, float yPos, int fontSize = 25) -> ui::Button* {
        auto btn = ui::Button::create("button_normal.png", "button_clicked.png", "", ui::Widget::TextureResType::PLIST);
        btn->setTitleText(text);
        btn->setTitleFontName("fonts/Darling Coffee.ttf");
        btn->setTitleColor(Color3B::WHITE);
        btn->setTitleFontSize(fontSize);
        btn->setPosition(Vec2(_visibleSize.width / 2, yPos));

        // Scale feedback on touch
        btn->addTouchEventListener([btn](Object*, ui::Widget::TouchEventType type) {
            switch (type)
            {
            case ui::Widget::TouchEventType::BEGAN:
                btn->runAction(ScaleTo::create(0.1f, 0.95f));
                break;
            case ui::Widget::TouchEventType::ENDED:
            case ui::Widget::TouchEventType::CANCELED:
                btn->runAction(ScaleTo::create(0.1f, 1.0f));
                break;
            default:
                break;
            }
        });

        addChild(btn, 10);
        return btn;
    };

    // === NOW create the buttons ===
    auto playBtn    = createCleanButton("Play", _visibleSize.height * 0.55f);
    auto creditsBtn = createCleanButton("Credits", _visibleSize.height * 0.42f);
    auto quitBtn    = createCleanButton("Quit", _visibleSize.height * 0.30f);

    // === Plane movement function ===
    auto flyPlaneToButton = [this](ui::Button* targetBtn, bool isInitial = false) {
        float buttonBottom = targetBtn->getPositionY() - targetBtn->getContentSize().height / 2;
        float offsetY      = 60.0f;
        Vec2 targetPos     = Vec2(targetBtn->getPositionX(), buttonBottom - offsetY);
        float duration     = isInitial ? 1.2f : 0.7f;
        _playerPlane->stopAllActionsByTag(999);
        auto move   = EaseOut::create(MoveTo::create(duration, targetPos), 2.0f);
        float angle = (targetBtn->getPositionY() > _playerPlane->getPositionY()) ? 0.0f : 12.0f;
        auto rotate = RotateTo::create(duration * 0.8f, angle);

        auto arriveSeq = Sequence::create(Spawn::create(move, rotate, nullptr), ScaleTo::create(0.08f, 0.55f),
                                          ScaleTo::create(0.12f, 0.5f), nullptr);
        arriveSeq->setTag(999);
        _playerPlane->runAction(arriveSeq);

        if (!isInitial)
        {
            _playerPlane->runAction(
                Sequence::create(DelayTime::create(duration + 0.2f), RotateTo::create(0.4f, 0.0f), nullptr));
        }
    };

    // Initial fly-in after a short delay
    this->runAction(Sequence::create(
        DelayTime::create(0.5f),
        CallFunc::create([this, playBtn, flyPlaneToButton]() { flyPlaneToButton(playBtn, true); }), nullptr));

    // Touch effect: move plane when button is touched
    auto addSelectionEffect = [this, flyPlaneToButton](ui::Button* btn) {
        btn->addTouchEventListener([this, btn, flyPlaneToButton](Object*, ui::Widget::TouchEventType type) {
            if (type == ui::Widget::TouchEventType::BEGAN)
            {
                flyPlaneToButton(btn);
            }
        });
    };

    addSelectionEffect(playBtn);
    addSelectionEffect(creditsBtn);
    addSelectionEffect(quitBtn);

    // Click callbacks
    playBtn->addClickEventListener([this](Object*) {
        AudioEngine::stop(_MenuMusicID);
        Director::getInstance()->replaceScene(TransitionFade::create(0.75f, WorldScene::create()));
    });

    creditsBtn->addClickEventListener([](Object*) {
        // TODO: Credits scene
    });

    quitBtn->addClickEventListener([](Object*) { Director::getInstance()->end(); });
}

// void WelcomeScene::onEnter() {
//     ax::Scene::onEnter();
//     ax::extension::Inspector::getInstance()->openForScene(this);
// }
// void WelcomeScene::onExit()
//{
//     ax::extension::Inspector::getInstance()->close();
//     ax::Scene::onExit();
//
// };
