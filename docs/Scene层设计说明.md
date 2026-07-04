# Scene 层设计说明

## 1. Scene 层定位

Scene 层是 Cocos 工程中的页面级组织层。

在 Match3Demo 中，Scene 层的核心职责是把 Core 层的玩法逻辑、View 层的棋盘表现、Controller 层的输入控制组合起来，形成一个可以运行的完整关卡。

Scene 层不应该直接实现三消算法。它更像一个总装配器和流程协调者：

- 创建关卡。
- 创建棋盘显示。
- 创建顶部目标 UI。
- 创建输入控制。
- 接收玩家输入。
- 调用 Core 层推进玩法。
- 把 Core 返回的事件交给 View 层播放。
- 管理输入开关和游戏状态。
- 在目标完成后显示结算。

Scene 层可以依赖 Cocos，因为它本来就是 Cocos 的页面入口。

Scene 层可以包含：

```cpp
#include "cocos2d.h"
#include "Core/Match3Game.h"
#include "View/BoardView.h"
#include "View/GoalPanel.h"
#include "View/EffectsLayer.h"
#include "Controller/InputController.h"
```

但 Scene 层不应该承担：

- 横向/纵向匹配扫描。
- 掉落算法。
- 行李箱命中判定。
- 道具联动规则表。
- 棋盘二维数组的底层修改。

这些属于 Core 层。

## 2. 推荐目录结构

```text
Classes/
  Scene/
    GameScene.h
    GameScene.cpp
```

当前项目中的 `HelloWorldScene.h/.cpp` 是 Cocos 默认模板。后续正式实现三消 Demo 时，建议新增 `GameScene`，然后在 `AppDelegate.cpp` 中从 `HelloWorld::createScene()` 切换到 `GameScene::createScene()`。

## 3. GameScene 职责

`GameScene` 是三消关卡的主场景。

它应该负责：

1. 初始化关卡配置。
2. 创建 `match3::Match3Game`。
3. 创建 `BoardView`。
4. 创建 `GoalPanel`。
5. 创建 `EffectsLayer`。
6. 创建 `InputController`。
7. 处理玩家交换请求。
8. 根据 Core 层事件驱动 View 层表现。
9. 控制输入锁，避免动画期间重复操作。
10. 处理胜利结算。

它不应该负责：

1. 直接扫描三连。
2. 直接修改棋盘底层数组。
3. 直接判断行李箱是否被击中。
4. 写大量格子特效细节。
5. 把所有 UI 和动画逻辑都写在一个巨大函数里。

## 4. GameScene.h 推荐结构

```cpp
#pragma once

#include "cocos2d.h"
#include "Core/Match3Game.h"

class BoardView;
class GoalPanel;
class EffectsLayer;
class InputController;

class GameScene : public cocos2d::Scene {
public:
    static cocos2d::Scene* createScene();

    virtual bool init() override;

    CREATE_FUNC(GameScene);

private:
    void initGame();
    void initViews();
    void initInput();

    void onSwapRequested(match3::GridPos from, match3::GridPos to);
    void playEvents(const std::vector<match3::GameEvent>& events);
    void onEventPlaybackFinished();
    void showWinResult();

private:
    std::unique_ptr<match3::Match3Game> game_;

    BoardView* boardView_ = nullptr;
    GoalPanel* goalPanel_ = nullptr;
    EffectsLayer* effectsLayer_ = nullptr;
    InputController* inputController_ = nullptr;

    bool inputLocked_ = false;
};
```

说明：

- `game_` 使用 `std::unique_ptr` 管理，因为 Core 层对象不是 Cocos `Ref` 对象，不应该用 `addChild()` 管理。
- `BoardView`、`GoalPanel`、`EffectsLayer`、`InputController` 是 Cocos 节点或辅助对象，可以由 Cocos 场景树管理。
- `inputLocked_` 用来避免动画播放期间再次触发交换。

## 5. GameScene.cpp 推荐流程

### 5.1 createScene

```cpp
cocos2d::Scene* GameScene::createScene() {
    return GameScene::create();
}
```

和当前 `HelloWorld::createScene()` 类似，`CREATE_FUNC(GameScene)` 会负责创建对象并调用 `init()`。

### 5.2 init

```cpp
bool GameScene::init() {
    if (!Scene::init()) {
        return false;
    }

    initGame();
    initViews();
    initInput();

    return true;
}
```

`init()` 里只保留高层流程，不要把所有细节堆进去。

### 5.3 initGame

```cpp
void GameScene::initGame() {
    match3::LevelConfig config;
    config.board.rows = 8;
    config.board.cols = 9;
    config.board.colorCount = 4;
    config.luggageTarget = 33;

    // TODO: 根据演示视频配置初始行李箱布局。
    game_ = std::make_unique<match3::Match3Game>(config);
}
```

这里负责创建 Core 层总控对象。

第一版可以先硬编码关卡配置，后续再改成读取 JSON 或 C++ 配置表。

### 5.4 initViews

```cpp
void GameScene::initViews() {
    auto visibleSize = cocos2d::Director::getInstance()->getVisibleSize();
    auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();

    goalPanel_ = GoalPanel::create();
    goalPanel_->setPosition(...);
    goalPanel_->setRemaining(game_->remainingLuggage());
    addChild(goalPanel_, 10);

    effectsLayer_ = EffectsLayer::create();
    addChild(effectsLayer_, 20);

    boardView_ = BoardView::create();
    boardView_->setup(game_->board());
    boardView_->setPosition(...);
    addChild(boardView_, 5);
}
```

层级建议：

```text
z = 0   背景
z = 5   BoardView
z = 10  GoalPanel
z = 20  EffectsLayer
z = 30  结算层
```

### 5.5 initInput

```cpp
void GameScene::initInput() {
    inputController_ = InputController::create();
    inputController_->bindBoardView(boardView_);
    inputController_->setSwapCallback([this](match3::GridPos from, match3::GridPos to) {
        onSwapRequested(from, to);
    });
    addChild(inputController_, 30);
}
```

`InputController` 只负责识别输入，不负责推进玩法规则。

### 5.6 onSwapRequested

```cpp
void GameScene::onSwapRequested(match3::GridPos from, match3::GridPos to) {
    if (inputLocked_) {
        return;
    }

    inputLocked_ = true;

    auto events = game_->trySwap(from, to);
    playEvents(events);
}
```

这里是 Scene 层最关键的流程：

```text
用户输入
  -> GameScene
  -> Match3Game::trySwap
  -> 返回事件列表
  -> BoardView / EffectsLayer 播放表现
```

### 5.7 playEvents

第一版可以同步刷新：

```cpp
void GameScene::playEvents(const std::vector<match3::GameEvent>& events) {
    boardView_->applyEventsImmediately(events, game_->board());
    goalPanel_->setRemaining(game_->remainingLuggage());

    if (game_->state() == match3::GameState::Finished) {
        showWinResult();
        return;
    }

    inputLocked_ = false;
}
```

后续有动画后，改成异步队列：

```text
播放 Swap
播放 ClearCells
播放 HitLuggage
播放 DropCells
播放 FillCells
播放 CreateSpecial
播放 Win
```

全部播放完成后调用：

```cpp
onEventPlaybackFinished();
```

### 5.8 showWinResult

```cpp
void GameScene::showWinResult() {
    inputLocked_ = true;
    effectsLayer_->playWinEffect();
}
```

演示视频里最终显示 `Great` 和行李箱发光效果，这部分属于 Scene + EffectsLayer 的配合。

## 6. AppDelegate 如何切换到 GameScene

当前项目在 `AppDelegate.cpp` 中运行的是：

```cpp
auto scene = HelloWorld::createScene();
director->runWithScene(scene);
```

后续应改为：

```cpp
#include "Scene/GameScene.h"
```

并替换：

```cpp
auto scene = GameScene::createScene();
director->runWithScene(scene);
```

这样程序启动后进入的就是三消场景，而不是默认 HelloWorld 模板。

## 7. Scene 层和 Core 层的交互

Scene 层只应该通过 `Match3Game` 操作玩法。

推荐：

```cpp
auto events = game_->trySwap(from, to);
```

不推荐：

```cpp
game_->board().swapCells(a, b);
matchFinder.findMatches(game_->board());
gravityResolver.apply(game_->board());
```

原因是这样会让 Scene 层知道太多规则细节，后续很容易变成“上帝类”。

## 8. Scene 层和 View 层的交互

Scene 层负责调度 View 层。

典型调用：

```cpp
boardView_->setup(game_->board());
boardView_->playEvents(events, game_->board(), callback);
goalPanel_->setRemaining(game_->remainingLuggage());
effectsLayer_->playSpecialEffect(...);
```

View 层不应该主动推进玩法状态。

例如 `TileView` 被点击时，不应该自己调用 `Match3Game::trySwap()`。点击事件应该先到 `InputController`，再到 `GameScene`，最后由 `GameScene` 调用 Core。

## 9. Scene 层状态管理

建议 Scene 层维护一个简单输入锁：

```cpp
bool inputLocked_ = false;
```

当玩家开始一次操作后：

```text
inputLocked_ = true
```

当所有事件动画播放完后：

```text
inputLocked_ = false
```

胜利后保持锁定：

```text
inputLocked_ = true
```

这样可以避免动画期间玩家重复拖动导致状态混乱。

## 10. 第一版实现建议

第一版 `GameScene` 不必一开始就实现复杂动画。推荐先实现：

1. 创建 `Match3Game`。
2. 创建 `BoardView` 并画出棋盘。
3. 创建 `GoalPanel` 显示剩余行李箱。
4. 接入 `InputController`。
5. 玩家交换后直接刷新棋盘。
6. 等逻辑稳定后再加动画队列。

也就是说，第一版可以是“能玩但动画很简单”，后续再打磨表现。

## 11. 面试展示重点

Scene 层可以重点说明：

1. `GameScene` 不是规则类，而是流程协调类。
2. 所有三消规则都在 Core 层。
3. 表现层通过事件列表播放动画。
4. 输入期间有锁，避免异步动画和玩家操作冲突。
5. `AppDelegate` 只负责启动场景，不承载玩法逻辑。

这能体现你理解 Cocos 的场景机制，也理解游戏逻辑和表现解耦。
