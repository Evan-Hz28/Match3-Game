# View 层设计说明

## 1. View 层定位

View 层是 Match3Demo 的表现层，负责把 Core 层的数据和事件转换成玩家能看到的画面、动画和特效。

View 层可以依赖 Cocos，因为它的核心工作就是显示：

- 显示棋盘。
- 显示普通元素。
- 显示行李箱。
- 显示特殊道具。
- 播放交换动画。
- 播放消除动画。
- 播放掉落动画。
- 播放火箭、炸弹、十字清除等特效。
- 显示顶部目标栏。
- 显示通关结算。

View 层不应该决定玩法规则。

例如：

- 不应该判断是否三连。
- 不应该判断交换是否合法。
- 不应该决定掉落后生成什么颜色。
- 不应该判断行李箱是否被击中。
- 不应该直接修改 Core 的棋盘数据。

View 层消费 Core 层结果，尤其是 `GameEvent`。

## 2. 推荐目录结构

```text
Classes/
  View/
    BoardView.h
    BoardView.cpp
    TileView.h
    TileView.cpp
    GoalPanel.h
    GoalPanel.cpp
    EffectsLayer.h
    EffectsLayer.cpp
```

这几个类都可以继承 Cocos 的节点类型。

建议：

```text
BoardView     -> cocos2d::Node
TileView      -> cocos2d::Node 或 cocos2d::Sprite
GoalPanel     -> cocos2d::Node
EffectsLayer  -> cocos2d::Node
```

## 3. BoardView

### 3.1 职责

`BoardView` 是棋盘整体显示层。

它负责：

- 创建所有 `TileView`。
- 保存 `GridPos -> TileView` 的映射。
- 把棋盘坐标转换成 Cocos 坐标。
- 根据 Core 的 `Board` 初始化棋盘画面。
- 根据事件播放交换、消除、掉落、生成道具等动画。
- 提供点击坐标到棋盘格子的转换能力，供 `InputController` 使用。

它不负责：

- 判断三消。
- 决定格子是否可交换。
- 修改 Core 棋盘。

### 3.2 推荐头文件

```cpp
#pragma once

#include "cocos2d.h"
#include "Core/Board.h"
#include "Core/GameEvent.h"

class TileView;

class BoardView : public cocos2d::Node {
public:
    CREATE_FUNC(BoardView);

    virtual bool init() override;

    void setup(const match3::Board& board);
    void refresh(const match3::Board& board);
    void refreshCell(const match3::Board& board, match3::GridPos pos);

    bool hitTest(const cocos2d::Vec2& worldPos, match3::GridPos* outPos) const;
    cocos2d::Vec2 positionForCell(match3::GridPos pos) const;

    void playEvents(
        const std::vector<match3::GameEvent>& events,
        const match3::Board& finalBoard,
        const std::function<void()>& onFinished);

    void applyEventsImmediately(
        const std::vector<match3::GameEvent>& events,
        const match3::Board& finalBoard);

private:
    void createTiles(const match3::Board& board);
    void clearTiles();

    void playSwap(const match3::GameEvent& event);
    void playInvalidSwap(const match3::GameEvent& event);
    void playClearCells(const match3::GameEvent& event);
    void playDropCells(const match3::GameEvent& event);
    void playFillCells(const match3::GameEvent& event);
    void playCreateSpecial(const match3::GameEvent& event);

private:
    int rows_ = 0;
    int cols_ = 0;
    float cellSize_ = 64.0f;
    cocos2d::Vec2 boardOrigin_;

    std::vector<std::vector<TileView*>> tiles_;
};
```

### 3.3 坐标转换

Core 使用 `row/col`，Cocos 使用像素坐标。

推荐规则：

```text
row = 0 是棋盘最上面一行
col = 0 是棋盘最左边一列
```

如果 `boardOrigin_` 是棋盘左下角，则：

```cpp
cocos2d::Vec2 BoardView::positionForCell(match3::GridPos pos) const {
    float x = boardOrigin_.x + (pos.col + 0.5f) * cellSize_;
    float y = boardOrigin_.y + (rows_ - pos.row - 0.5f) * cellSize_;
    return cocos2d::Vec2(x, y);
}
```

这里需要注意：Cocos 的 Y 轴向上，而棋盘 `row` 是向下增长，所以要用 `rows_ - pos.row - 0.5f`。

### 3.4 hitTest

`hitTest` 用于把鼠标或触摸点转换为棋盘坐标。

逻辑：

```text
1. 把 worldPos 转换到 BoardView 本地坐标。
2. 减去 boardOrigin_。
3. 根据 cellSize_ 算出 col。
4. 根据 y 反推 row。
5. 判断是否在棋盘范围内。
```

这样 `InputController` 不需要知道棋盘摆放细节。

## 4. TileView

### 4.1 职责

`TileView` 是单个格子的表现。

它负责：

- 显示普通颜色元素。
- 显示行李箱。
- 显示特殊道具。
- 播放选中效果。
- 播放消除效果。
- 播放生成效果。
- 播放轻微缩放、闪烁等反馈。

它不负责：

- 保存玩法状态。
- 判断自身是否能被消除。
- 判断是否命中行李箱。

### 4.2 推荐头文件

```cpp
#pragma once

#include "cocos2d.h"
#include "Core/Cell.h"

class TileView : public cocos2d::Node {
public:
    CREATE_FUNC(TileView);

    virtual bool init() override;

    void setCell(const match3::Cell& cell);
    void setSelected(bool selected);

    void playSpawn();
    void playClear(const std::function<void()>& onFinished = nullptr);
    void playHit();

private:
    void updateVisual();
    std::string textureForCell(const match3::Cell& cell) const;

private:
    match3::Cell cell_;
    cocos2d::Sprite* baseSprite_ = nullptr;
    cocos2d::Sprite* specialSprite_ = nullptr;
    cocos2d::Node* selectionNode_ = nullptr;
};
```

### 4.3 显示策略

建议把普通元素和特殊道具分层：

```text
TileView
  baseSprite_       普通元素或行李箱
  specialSprite_    火箭、炸弹、十字道具覆盖层
  selectionNode_    选中高亮
```

这样普通元素变成特殊道具时，不需要替换整个节点，只需要更新覆盖层。

### 4.4 资源命名建议

可以先临时使用简单图片，后续替换素材。

建议资源命名：

```text
Resources/
  match3/
    tile_red.png
    tile_green.png
    tile_blue.png
    tile_yellow.png
    tile_cyan.png
    luggage.png
    rocket_row.png
    rocket_col.png
    rect_bomb.png
    cross_bomb.png
    cell_bg.png
```

`textureForCell` 根据 `Cell` 返回对应图片路径。

## 5. GoalPanel

### 5.1 职责

`GoalPanel` 是顶部目标显示栏。

对应演示视频顶部的行李箱图标和剩余数量。

它负责：

- 显示目标背景。
- 显示行李箱图标。
- 显示剩余数量。
- 数量变化时播放跳动或缩放动画。

它不负责：

- 计算剩余数量。
- 判断关卡是否胜利。

### 5.2 推荐头文件

```cpp
#pragma once

#include "cocos2d.h"

class GoalPanel : public cocos2d::Node {
public:
    CREATE_FUNC(GoalPanel);

    virtual bool init() override;

    void setRemaining(int count);
    int remaining() const;

    void playCollectFeedback();

private:
    cocos2d::Sprite* bg_ = nullptr;
    cocos2d::Sprite* luggageIcon_ = nullptr;
    cocos2d::Label* countLabel_ = nullptr;

    int remaining_ = 0;
};
```

### 5.3 更新规则

Scene 层每次 Core 事件播放完后调用：

```cpp
goalPanel_->setRemaining(game_->remainingLuggage());
```

如果有 `HitLuggage` 事件，可以播放：

```cpp
goalPanel_->playCollectFeedback();
```

## 6. EffectsLayer

### 6.1 职责

`EffectsLayer` 是全屏特效层。

它负责：

- 火箭横向/纵向清除特效。
- 矩形炸弹爆炸特效。
- 十字炸弹整行整列特效。
- 行李箱飞向目标栏效果。
- 胜利结算 `Great` 效果。

它不负责：

- 决定哪些格子被清除。
- 决定目标是否完成。

### 6.2 推荐头文件

```cpp
#pragma once

#include "cocos2d.h"
#include "Core/Match3Types.h"

class EffectsLayer : public cocos2d::Node {
public:
    CREATE_FUNC(EffectsLayer);

    virtual bool init() override;

    void playRocketRow(const cocos2d::Vec2& center);
    void playRocketCol(const cocos2d::Vec2& center);
    void playRectBomb(const cocos2d::Vec2& center);
    void playCrossBomb(const cocos2d::Vec2& center);
    void playLuggageCollect(const cocos2d::Vec2& from, const cocos2d::Vec2& to);
    void playWinEffect();
};
```

### 6.3 特效播放建议

第一版可以用简单 Cocos 动作实现：

- `ScaleTo`
- `FadeOut`
- `MoveTo`
- `Sequence`
- `Spawn`
- `CallFunc`

例如消除效果：

```cpp
tile->runAction(Sequence::create(
    Spawn::create(
        ScaleTo::create(0.12f, 0.0f),
        FadeOut::create(0.12f),
        nullptr),
    CallFunc::create(onFinished),
    nullptr));
```

面试 Demo 不一定需要复杂粒子，但一定要保证表现和逻辑一致。

## 7. View 层如何消费 GameEvent

Core 层返回：

```cpp
std::vector<match3::GameEvent> events;
```

View 层根据事件类型播放表现。

示例：

```cpp
switch (event.type) {
case GameEventType::Swap:
    playSwap(event);
    break;
case GameEventType::InvalidSwap:
    playInvalidSwap(event);
    break;
case GameEventType::ClearCells:
    playClearCells(event);
    break;
case GameEventType::DropCells:
    playDropCells(event);
    break;
case GameEventType::FillCells:
    playFillCells(event);
    break;
case GameEventType::CreateSpecial:
    playCreateSpecial(event);
    break;
default:
    break;
}
```

第一版也可以不用动画，直接：

```cpp
boardView_->refresh(game.board());
```

等玩法正确后再逐步补动画。

## 8. 动画队列建议

三消表现通常是异步的：

```text
交换动画完成
  -> 消除动画
  -> 行李箱收集动画
  -> 掉落动画
  -> 新元素生成动画
  -> 再次消除
```

如果一口气同步刷新，画面会跳变。建议后期在 `BoardView` 中实现事件队列。

伪流程：

```cpp
void BoardView::playEvents(events, finalBoard, onFinished) {
    currentEvents_ = events;
    finalBoard_ = finalBoard;
    onFinished_ = onFinished;
    playNextEvent();
}
```

每个事件播放完调用：

```cpp
playNextEvent();
```

全部播放完：

```cpp
refresh(finalBoard_);
onFinished_();
```

## 9. View 层和 Core 层的数据一致性

建议原则：

```text
Core 是真相。
View 是 Core 的可视化。
```

如果动画中途 View 的显示和 Core 暂时不一致，这是允许的，因为动画需要时间。但动画结束后必须调用：

```cpp
boardView_->refresh(game_->board());
```

保证最终画面和 Core 数据一致。

## 10. 第一版实现建议

第一版 View 层可以简化：

1. `BoardView::setup()` 把棋盘全部画出来。
2. `InputController` 触发交换后，直接调用 Core。
3. Core 返回事件后，先不逐个播动画。
4. 直接 `BoardView::refresh()`。
5. `GoalPanel::setRemaining()`。

等逻辑稳定后再加：

- 交换动画。
- 消除动画。
- 掉落动画。
- 道具特效。
- 胜利特效。

## 11. 面试展示重点

View 层可以重点说明：

1. View 不拥有玩法规则，只展示 Core 状态。
2. 棋盘坐标和像素坐标通过 `BoardView` 统一转换。
3. 单个格子的表现封装在 `TileView`。
4. 顶部目标栏封装在 `GoalPanel`。
5. 大范围特效集中在 `EffectsLayer`。
6. 事件驱动动画，避免表现层反向修改规则数据。

这能体现你对 Cocos 场景树、节点组合和游戏表现层分工的理解。
