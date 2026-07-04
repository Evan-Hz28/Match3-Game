#pragma once

#include <memory>
#include <vector>
#include "cocos2d.h"
#include "Core/GameEvent.h"
#include "Core/Match3Game.h"

class BoardView;
class EffectsLayer;
class GoalPanel;
class InputController;

class GameScene : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();

    bool init() override;

    CREATE_FUNC(GameScene);

private:
    void initGame();
    void initViews();
    void initInput();

    void onSwapRequested(match3::GridPos from, match3::GridPos to);
    void playEvents(const std::vector<match3::GameEvent>& events);
    void onEventPlaybackFinished();
    void showWinResult();

    bool hasEventType(const std::vector<match3::GameEvent>& events, match3::GameEventType type) const;

private:
    std::unique_ptr<match3::Match3Game> game_;

    BoardView* boardView_ = nullptr;
    GoalPanel* goalPanel_ = nullptr;
    EffectsLayer* effectsLayer_ = nullptr;
    InputController* inputController_ = nullptr;

    bool inputLocked_ = false;
};
