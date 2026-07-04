# Controller 层设计说明

## 1. Controller 层定位

Controller 层是输入控制层，负责把玩家的鼠标或触摸操作转换成玩法请求。

在 Match3Demo 中，Controller 层主要处理：

- 鼠标点击。
- 触摸点击。
- 拖拽方向。
- 选中格子。
- 判断拖动到哪个相邻格。
- 把一次交换请求交给 `GameScene`。

Controller 层不负责：

- 判断交换是否合法。
- 判断是否形成三连。
- 执行消除。
- 执行掉落。
- 直接修改棋盘数据。
- 播放复杂动画。

这些分别属于 Core 层和 View 层。

Controller 层的职责可以总结为：

```text
屏幕输入 -> 棋盘坐标 -> 交换请求
```

## 2. 推荐目录结构

```text
Classes/
  Controller/
    InputController.h
    InputController.cpp
```

第一版只需要一个 `InputController`。后续如果输入逻辑复杂，可以再拆分：

```text
DragGestureRecognizer
SelectionController
```

但当前面试 Demo 没必要过度拆分。

## 3. InputController 职责

`InputController` 负责监听 Cocos 输入事件。

它应该做：

1. 接收鼠标或触摸开始事件。
2. 判断是否点中棋盘格。
3. 记录起始格子。
4. 接收移动事件。
5. 判断拖动方向是否超过阈值。
6. 根据方向得到目标相邻格。
7. 发出交换请求。
8. 接收触摸结束事件，处理点击选中式交换。

它不应该做：

1. 调用 `MatchFinder`。
2. 调用 `GravityResolver`。
3. 直接 `board.swapCells()`。
4. 直接刷新棋盘。

## 4. InputController.h 推荐结构

```cpp
#pragma once

#include <functional>
#include "cocos2d.h"
#include "Core/Match3Types.h"

class BoardView;

class InputController : public cocos2d::Node {
public:
    using SwapCallback = std::function<void(match3::GridPos from, match3::GridPos to)>;

    CREATE_FUNC(InputController);

    virtual bool init() override;

    void bindBoardView(BoardView* boardView);
    void setSwapCallback(SwapCallback callback);
    void setInputEnabled(bool enabled);

private:
    bool onTouchBegan(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchMoved(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchEnded(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchCancelled(cocos2d::Touch* touch, cocos2d::Event* event);

    bool tryGetTouchedCell(cocos2d::Touch* touch, match3::GridPos* outPos) const;
    bool tryBuildSwapByDrag(const cocos2d::Vec2& delta, match3::GridPos* outTarget) const;
    void resetGesture();

private:
    BoardView* boardView_ = nullptr;
    SwapCallback swapCallback_;

    bool inputEnabled_ = true;
    bool draggingTriggered_ = false;

    match3::GridPos selectedPos_;
    bool hasSelectedPos_ = false;

    match3::GridPos touchStartPos_;
    bool hasTouchStartPos_ = false;

    cocos2d::Vec2 touchStartWorld_;
    float dragThreshold_ = 20.0f;
};
```

## 5. 输入方式设计

三消通常支持两种操作：

### 5.1 拖拽交换

玩家按下某个格子，然后朝上下左右拖动。

流程：

```text
TouchBegan
  -> 判断起始格
  -> 记录起始格和起始坐标

TouchMoved
  -> 计算移动向量
  -> 超过阈值后判断主方向
  -> 得到相邻目标格
  -> 发出 swapCallback(from, to)
  -> 本次拖拽标记为已触发

TouchEnded
  -> 如果已经拖拽触发，则清理状态
```

### 5.2 点击选中交换

玩家先点一个格子，再点相邻另一个格子。

流程：

```text
第一次点击
  -> 记录 selectedPos
  -> 通知 BoardView 显示选中高亮

第二次点击
  -> 如果和 selectedPos 相邻，发出交换请求
  -> 如果不相邻，改为选中新格子
```

第一版可以只做拖拽交换。点击选中可以后续补。

## 6. 触摸事件注册

`InputController::init()` 中注册 Cocos 触摸监听：

```cpp
bool InputController::init() {
    if (!Node::init()) {
        return false;
    }

    auto listener = cocos2d::EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);

    listener->onTouchBegan = CC_CALLBACK_2(InputController::onTouchBegan, this);
    listener->onTouchMoved = CC_CALLBACK_2(InputController::onTouchMoved, this);
    listener->onTouchEnded = CC_CALLBACK_2(InputController::onTouchEnded, this);
    listener->onTouchCancelled = CC_CALLBACK_2(InputController::onTouchCancelled, this);

    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);

    return true;
}
```

说明：

- `EventListenerTouchOneByOne` 表示一次处理一个触摸点。
- `setSwallowTouches(true)` 表示事件被当前监听器消费后，不继续传给下面的节点。
- `CC_CALLBACK_2` 是 Cocos 的回调绑定宏。

Windows 鼠标点击在 Cocos 中通常也会走触摸事件，所以先用 Touch 事件即可。

## 7. onTouchBegan

推荐逻辑：

```cpp
bool InputController::onTouchBegan(cocos2d::Touch* touch, cocos2d::Event* event) {
    if (!inputEnabled_ || boardView_ == nullptr) {
        return false;
    }

    match3::GridPos pos;
    if (!tryGetTouchedCell(touch, &pos)) {
        return false;
    }

    touchStartPos_ = pos;
    hasTouchStartPos_ = true;
    touchStartWorld_ = touch->getLocation();
    draggingTriggered_ = false;

    return true;
}
```

返回 `true` 表示本次触摸被 Controller 接管，后续会收到 moved/ended。

## 8. onTouchMoved

推荐逻辑：

```cpp
void InputController::onTouchMoved(cocos2d::Touch* touch, cocos2d::Event* event) {
    if (!inputEnabled_ || !hasTouchStartPos_ || draggingTriggered_) {
        return;
    }

    cocos2d::Vec2 delta = touch->getLocation() - touchStartWorld_;

    match3::GridPos target;
    if (!tryBuildSwapByDrag(delta, &target)) {
        return;
    }

    draggingTriggered_ = true;

    if (swapCallback_) {
        swapCallback_(touchStartPos_, target);
    }
}
```

一旦拖拽触发，就不要在同一次触摸中重复触发第二次交换。

## 9. 拖拽方向判断

`tryBuildSwapByDrag` 负责把移动向量转换成相邻格：

```cpp
bool InputController::tryBuildSwapByDrag(const cocos2d::Vec2& delta, match3::GridPos* outTarget) const {
    if (delta.length() < dragThreshold_) {
        return false;
    }

    match3::GridPos target = touchStartPos_;

    if (std::abs(delta.x) > std::abs(delta.y)) {
        target.col += delta.x > 0 ? 1 : -1;
    } else {
        target.row += delta.y > 0 ? -1 : 1;
    }

    *outTarget = target;
    return true;
}
```

注意：

- Cocos 坐标中 `y` 向上。
- 棋盘坐标中 `row` 向下。
- 所以上滑时 `row - 1`，下滑时 `row + 1`。

目标格是否在棋盘内，可以让 Core 层最终判断。Controller 也可以通过 `BoardView` 做一次粗略检查。

## 10. onTouchEnded

如果第一版只支持拖拽，`onTouchEnded` 只需要清理状态：

```cpp
void InputController::onTouchEnded(cocos2d::Touch* touch, cocos2d::Event* event) {
    resetGesture();
}
```

如果支持点击选中交换，则需要在这里处理：

```text
如果本次没有拖拽触发：
  - 如果没有 selectedPos，设置选中。
  - 如果已有 selectedPos，并且当前点击格与其相邻，触发交换。
  - 如果不相邻，切换选中格。
```

选中高亮可以通过 `BoardView` 或 `TileView` 显示。

## 11. 输入开关

Scene 层播放动画时应该禁用输入。

`InputController` 提供：

```cpp
void InputController::setInputEnabled(bool enabled) {
    inputEnabled_ = enabled;
    if (!enabled) {
        resetGesture();
    }
}
```

Scene 层使用：

```cpp
inputController_->setInputEnabled(false);
boardView_->playEvents(events, game_->board(), [this]() {
    inputController_->setInputEnabled(true);
});
```

胜利后不再恢复输入。

## 12. Controller 和 BoardView 的关系

Controller 需要知道玩家点中了哪个格子，但不应该自己计算棋盘像素布局。

推荐：

```cpp
bool InputController::tryGetTouchedCell(cocos2d::Touch* touch, match3::GridPos* outPos) const {
    return boardView_ && boardView_->hitTest(touch->getLocation(), outPos);
}
```

也就是说，棋盘坐标转换由 `BoardView` 统一管理。

## 13. Controller 和 GameScene 的关系

Controller 不直接持有 `Match3Game`。

它通过回调通知 `GameScene`：

```cpp
inputController_->setSwapCallback([this](match3::GridPos from, match3::GridPos to) {
    onSwapRequested(from, to);
});
```

这样 Controller 只负责输入识别，玩法推进仍由 Scene 层协调。

## 14. 错误输入处理

Controller 层可以过滤明显无效输入：

- 没点到棋盘。
- 拖动距离太短。
- 同一次触摸已经触发过交换。

但这些最终仍应由 Core 层兜底：

- 坐标越界。
- 两格不相邻。
- 目标格是行李箱。
- 普通交换没有形成匹配。

原因是 Controller 是表现输入层，不应该成为玩法正确性的唯一保障。

## 15. 第一版实现建议

第一版只做最小输入闭环：

1. 支持拖拽交换。
2. 不做点击选中。
3. 动画期间禁用输入。
4. 拖动超过阈值后只触发一次。
5. 目标格越界交给 Core 返回无效结果。

这样可以最快让棋盘可操作。

后续再加：

- 点击选中。
- 选中高亮。
- 无效操作震动或回弹。
- 鼠标悬停提示。

## 16. 面试展示重点

Controller 层可以重点说明：

1. 输入识别和玩法规则分离。
2. 拖拽方向从像素坐标转换成 `row/col`。
3. 输入通过回调交给 `GameScene`，不直接操作 Core。
4. 动画期间禁用输入，避免异步状态错乱。
5. Core 层仍然会兜底校验交换合法性。

这能体现你对游戏输入链路和状态安全的理解。
