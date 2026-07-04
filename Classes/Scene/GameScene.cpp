#include "Scene/GameScene.h"

#include <algorithm>
#include "Controller/InputController.h"
#include "View/BoardView.h"
#include "View/EffectsLayer.h"
#include "View/GoalPanel.h"

USING_NS_CC;

Scene* GameScene::createScene() {
    return GameScene::create();
}

bool GameScene::init() {
    if (!Scene::init()) {
        return false;
    }

    initGame();
    initViews();
    initInput();

    return true;
}

void GameScene::initGame() {
    match3::LevelConfig config;
    config.board.rows = 8;
    config.board.cols = 9;
    config.board.colorCount = 5;
    config.initialLuggage = {
        match3::GridPos{7, 0},
        match3::GridPos{7, 8},
        match3::GridPos{6, 2},
        match3::GridPos{6, 6},
        match3::GridPos{5, 4}
    };
    config.luggageTarget = static_cast<int>(config.initialLuggage.size());

    game_ = std::make_unique<match3::Match3Game>(config);
}

void GameScene::initViews() {
    const Size visibleSize = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();

    auto background = LayerColor::create(Color4B(33, 46, 55, 255));
    addChild(background, 0);

    boardView_ = BoardView::create();
    boardView_->setup(game_->board());
    const Size boardSize = boardView_->boardSize();
    boardView_->setPosition(Vec2(
        origin.x + (visibleSize.width - boardSize.width) * 0.5f,
        origin.y + 70.0f));
    addChild(boardView_, 5);

    goalPanel_ = GoalPanel::create();
    goalPanel_->setRemaining(game_->remainingLuggage());
    goalPanel_->setPosition(Vec2(
        origin.x + visibleSize.width * 0.5f,
        origin.y + visibleSize.height - 40.0f));
    addChild(goalPanel_, 10);

    effectsLayer_ = EffectsLayer::create();
    effectsLayer_->setContentSize(visibleSize);
    effectsLayer_->setPosition(origin);
    addChild(effectsLayer_, 20);
}

void GameScene::initInput() {
    inputController_ = InputController::create();
    inputController_->bindBoardView(boardView_);
    inputController_->setSwapCallback([this](match3::GridPos from, match3::GridPos to) {
        onSwapRequested(from, to);
    });
    addChild(inputController_, 30);
}

void GameScene::onSwapRequested(match3::GridPos from, match3::GridPos to) {
    if (inputLocked_ || game_ == nullptr) {
        return;
    }

    inputLocked_ = true;
    if (inputController_ != nullptr) {
        inputController_->setInputEnabled(false);
    }

    std::vector<match3::GameEvent> events = game_->trySwap(from, to);
    playEvents(events);
}

void GameScene::playEvents(const std::vector<match3::GameEvent>& events) {
    if (hasEventType(events, match3::GameEventType::HitLuggage) && goalPanel_ != nullptr) {
        goalPanel_->playCollectFeedback();
    }

    boardView_->playEvents(events, game_->board(), [this]() {
        onEventPlaybackFinished();
    });
}

void GameScene::onEventPlaybackFinished() {
    if (goalPanel_ != nullptr) {
        goalPanel_->setRemaining(game_->remainingLuggage());
    }

    if (game_->state() == match3::GameState::Finished) {
        showWinResult();
        return;
    }

    inputLocked_ = false;
    if (inputController_ != nullptr) {
        inputController_->setInputEnabled(true);
    }
}

void GameScene::showWinResult() {
    inputLocked_ = true;
    if (inputController_ != nullptr) {
        inputController_->setInputEnabled(false);
    }
    if (effectsLayer_ != nullptr) {
        effectsLayer_->playWinEffect();
    }
}

bool GameScene::hasEventType(const std::vector<match3::GameEvent>& events, match3::GameEventType type) const {
    return std::any_of(events.begin(), events.end(), [type](const match3::GameEvent& event) {
        return event.type == type;
    });
}
