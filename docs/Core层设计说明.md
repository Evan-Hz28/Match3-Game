# Core 层设计说明

## 1. Core 层定位

Core 层是 Match3Demo 的玩法规则层，负责三消游戏的全部数据和规则计算。

它应该尽量保持为纯 C++ 代码，不依赖 `cocos2d.h`，也不直接创建 `Sprite`、`Label`、`Action`、`Menu` 等 Cocos 对象。这样做的目的有三个：

1. 让三消算法和 Cocos 表现解耦，便于阅读和维护。
2. 让核心逻辑可以脱离引擎单独调试或写单元测试。
3. 在面试场景中体现清晰的架构边界，而不是把输入、动画、消除、掉落全部堆在 `GameScene` 里。

Core 层只回答这些问题：

- 棋盘当前有哪些格子？
- 玩家交换是否合法？
- 当前是否有三连或特殊形状？
- 哪些格子应该被消除？
- 应该生成什么特殊道具？
- 消除后元素如何掉落和补充？
- 行李箱是否被击中？
- 关卡目标是否完成？

Core 层不回答这些问题：

- 某个果冻用哪张图片显示？
- 消除时播放什么粒子特效？
- 掉落动画持续多久？
- 鼠标或触摸事件如何监听？
- UI 数字如何缩放、跳动、变色？

这些属于 View、Scene、Controller 层。

## 2. 推荐目录结构

建议在 `Classes/Core` 下组织核心代码：

```text
Classes/
  Core/
    Match3Types.h
    BoardConfig.h
    Cell.h
    Board.h
    Board.cpp
    BoardInitializer.h
    BoardInitializer.cpp
    MatchFinder.h
    MatchFinder.cpp
    GravityResolver.h
    GravityResolver.cpp
    SpecialResolver.h
    SpecialResolver.cpp
    ComboResolver.h
    ComboResolver.cpp
    GoalTracker.h
    GoalTracker.cpp
    Match3Game.h
    Match3Game.cpp
    GameEvent.h
```

每个文件的职责应该尽量单一。不要把所有规则都写进一个巨大类里，否则后期很难排查三消连锁、道具联动和行李箱计数问题。

## 3. 依赖原则

Core 层内部可以依赖 C++ 标准库：

```cpp
#include <vector>
#include <unordered_set>
#include <random>
#include <functional>
```

Core 层不建议包含：

```cpp
#include "cocos2d.h"
```

如果某个 Core 类需要 Cocos 类型，例如 `Vec2`、`Size`、`Node`，通常说明职责边界已经混乱。Core 层应该使用自己的坐标类型，例如 `GridPos`，表现层再把 `GridPos` 转换成 Cocos 坐标。

推荐依赖方向：

```text
GameScene / BoardView / InputController
        |
        v
      Core
```

禁止反向依赖：

```text
Core -> GameScene
Core -> BoardView
Core -> TileView
Core -> cocos2d::Sprite
```

## 4. 核心数据模型

### 4.1 Match3Types.h

`Match3Types.h` 用来放所有 Core 层共享的基础枚举和轻量结构。

建议内容：

```cpp
#pragma once

#include <cstddef>

namespace match3 {

enum class CellColor {
    None,
    Red,
    Green,
    Blue,
    Yellow,
    Cyan
};

enum class SpecialType {
    None,
    RocketRow,
    RocketCol,
    RectBomb,
    CrossBomb
};

enum class CellKind {
    Empty,
    Normal,
    Luggage
};

enum class GameState {
    Idle,
    Swapping,
    Matching,
    Resolving,
    Dropping,
    Finished
};

struct GridPos {
    int row = 0;
    int col = 0;

    bool operator==(const GridPos& other) const {
        return row == other.row && col == other.col;
    }
};

struct GridPosHash {
    std::size_t operator()(const GridPos& pos) const {
        return (static_cast<std::size_t>(pos.row) << 32)
             ^ static_cast<std::size_t>(pos.col);
    }
};

} // namespace match3
```

说明：

- `CellColor::None` 表示没有颜色，例如空格或行李箱。
- `SpecialType` 表示普通元素上是否叠加了特殊道具。
- `CellKind` 用来区分空格、普通可消除元素、行李箱障碍。
- `GridPos` 是棋盘坐标，使用 `row/col`，不使用像素坐标。

### 4.2 BoardConfig.h

`BoardConfig.h` 用来保存棋盘和关卡配置。

```cpp
#pragma once

#include <vector>
#include "Match3Types.h"

namespace match3 {

struct BoardConfig {
    int rows = 8;
    int cols = 9;
    int colorCount = 4;
};

struct LevelConfig {
    BoardConfig board;
    int luggageTarget = 33;
    std::vector<GridPos> initialLuggage;
};

} // namespace match3
```

说明：

- 演示视频中的棋盘更接近 `8 行 x 9 列`。
- 行李箱目标开局为 `33`。
- `initialLuggage` 用于配置初始行李箱位置。
- 后续如果要扩展多关卡，只需要读取不同 `LevelConfig`。

### 4.3 Cell.h

`Cell.h` 定义一个棋盘格的数据。

```cpp
#pragma once

#include "Match3Types.h"

namespace match3 {

struct Cell {
    CellKind kind = CellKind::Empty;
    CellColor color = CellColor::None;
    SpecialType special = SpecialType::None;

    bool isEmpty() const {
        return kind == CellKind::Empty;
    }

    bool isNormal() const {
        return kind == CellKind::Normal;
    }

    bool isLuggage() const {
        return kind == CellKind::Luggage;
    }

    bool hasSpecial() const {
        return special != SpecialType::None;
    }
};

} // namespace match3
```

设计要点：

- 行李箱不参与普通颜色匹配。
- 特殊道具建议挂在普通元素上，而不是单独作为一种 `CellKind`。
- 空格用于消除后的中间状态，掉落填充后应尽量不保留空格。

## 5. 棋盘容器：Board

### 5.1 文件

```text
Classes/Core/Board.h
Classes/Core/Board.cpp
```

### 5.2 职责

`Board` 是二维棋盘的数据容器，只负责保存和修改格子数据。

它不负责：

- 匹配检测。
- 掉落算法。
- 道具效果。
- UI 刷新。
- 动画播放。

### 5.3 推荐接口

```cpp
#pragma once

#include <vector>
#include "BoardConfig.h"
#include "Cell.h"

namespace match3 {

class Board {
public:
    explicit Board(BoardConfig config);

    int rows() const;
    int cols() const;

    bool isInside(GridPos pos) const;
    bool areAdjacent(GridPos a, GridPos b) const;

    const Cell& cellAt(GridPos pos) const;
    Cell& cellAt(GridPos pos);

    void setCell(GridPos pos, const Cell& cell);
    void clearCell(GridPos pos);
    void swapCells(GridPos a, GridPos b);

private:
    BoardConfig config_;
    std::vector<std::vector<Cell>> cells_;
};

} // namespace match3
```

### 5.4 实现注意点

`cells_` 建议使用 `cells_[row][col]`。

坐标系统统一为：

```text
row = 0 表示最上面一行
col = 0 表示最左边一列
```

这样和文档里的 `grid[row][col]` 保持一致。掉落时，元素应该朝 `row` 增大的方向移动。

## 6. 棋盘初始化：BoardInitializer

### 6.1 文件

```text
Classes/Core/BoardInitializer.h
Classes/Core/BoardInitializer.cpp
```

### 6.2 职责

对应开发计划书的任务 1：基础棋盘与元素生成。

职责包括：

- 初始化普通元素。
- 初始化行李箱障碍。
- 避免开局天然三连。
- 根据 `LevelConfig` 构造初始棋盘。

### 6.3 推荐接口

```cpp
#pragma once

#include <random>
#include "Board.h"
#include "BoardConfig.h"

namespace match3 {

class BoardInitializer {
public:
    explicit BoardInitializer(unsigned int seed = std::random_device{}());

    Board createBoard(const LevelConfig& config);

private:
    CellColor pickColorWithoutInitialMatch(const Board& board, GridPos pos, int colorCount);
    CellColor randomColor(int colorCount);

private:
    std::mt19937 rng_;
};

} // namespace match3
```

### 6.4 初始化规则

生成普通颜色时，只需要检查左侧两格和上方两格：

```text
如果左边两格颜色都等于当前候选颜色，则重抽。
如果上方两格颜色都等于当前候选颜色，则重抽。
```

原因是棋盘按从上到下、从左到右生成时，右侧和下方还不存在，不需要检查。

行李箱位置应该根据关卡配置写入：

```cpp
Cell luggage;
luggage.kind = CellKind::Luggage;
luggage.color = CellColor::None;
luggage.special = SpecialType::None;
```

## 7. 匹配检测：MatchFinder

### 7.1 文件

```text
Classes/Core/MatchFinder.h
Classes/Core/MatchFinder.cpp
```

### 7.2 职责

对应开发计划书的任务 3：匹配检测与基础消除。

职责包括：

- 扫描横向三连及以上。
- 扫描纵向三连及以上。
- 合并交叉匹配。
- 判断本次匹配是否生成特殊道具。
- 选择特殊道具生成位置 `pivot`。

### 7.3 推荐数据结构

```cpp
#pragma once

#include <vector>
#include "Board.h"

namespace match3 {

enum class MatchShape {
    Line3,
    Line4,
    Line5,
    TShape,
    LShape,
    Square2x2,
    Unknown
};

struct MatchGroup {
    std::vector<GridPos> cells;
    MatchShape shape = MatchShape::Unknown;
    SpecialType synthesize = SpecialType::None;
    GridPos pivot;
};

class MatchFinder {
public:
    std::vector<MatchGroup> findMatches(const Board& board) const;

private:
    std::vector<MatchGroup> findLineMatches(const Board& board) const;
    std::vector<MatchGroup> findSquareMatches(const Board& board) const;
    std::vector<MatchGroup> mergeAndClassify(const std::vector<MatchGroup>& rawGroups) const;
};

} // namespace match3
```

### 7.4 匹配规则

普通三消：

```text
连续 3 个或以上同色普通元素构成匹配。
行李箱不参与匹配。
空格不参与匹配。
```

特殊道具生成：

```text
横向 4 连 -> RocketCol
纵向 4 连 -> RocketRow
T 字形 -> RectBomb
2x2 四方格 -> CrossBomb
其他普通 3 连 -> 不生成道具
```

注意：文档中提到 L 型匹配，但没有明确 L 型生成什么道具。建议第一版先不处理 L 型生成，或把 L 型和 T 型都归为 `RectBomb`，但必须在设计文档和代码注释里明确。

### 7.5 pivot 选择

`pivot` 是生成特殊道具的位置。

推荐规则：

1. 如果本次匹配来自玩家交换，则优先使用玩家移动后的目标格。
2. 如果是连锁自然匹配，则使用匹配组中心或第一个交叉点。
3. 如果是 2x2 方块，则使用玩家交换涉及的格子；无交换来源时使用左上角或中心近似位置。

为了支持这个规则，后续 `Match3Game::trySwap()` 可以把交换位置传给 `MatchFinder` 或后处理逻辑。

## 8. 消除与事件：GameEvent

### 8.1 文件

```text
Classes/Core/GameEvent.h
```

### 8.2 职责

Core 层不播放动画，但应该告诉表现层发生了什么。

建议用事件描述玩法结果：

```cpp
#pragma once

#include <vector>
#include "Match3Types.h"

namespace match3 {

enum class GameEventType {
    Swap,
    InvalidSwap,
    ClearCells,
    CreateSpecial,
    HitLuggage,
    DropCells,
    FillCells,
    TriggerSpecial,
    TriggerCombo,
    Win
};

struct GameEvent {
    GameEventType type;
    std::vector<GridPos> cells;
    GridPos from;
    GridPos to;
    SpecialType special = SpecialType::None;
};

} // namespace match3
```

表现层可以根据事件播放动画：

- `Swap`：播放交换动画。
- `InvalidSwap`：播放交换再回弹。
- `ClearCells`：播放消除特效。
- `CreateSpecial`：在某格显示特殊道具。
- `HitLuggage`：播放行李箱破碎或飞向目标栏。
- `DropCells`：播放下落。
- `Win`：播放结算。

## 9. 掉落和补充：GravityResolver

### 9.1 文件

```text
Classes/Core/GravityResolver.h
Classes/Core/GravityResolver.cpp
```

### 9.2 职责

对应开发计划书的任务 4：元素掉落与填充。

职责包括：

- 消除后按列压缩棋盘。
- 顶部生成新普通元素。
- 返回掉落和补充信息。

### 9.3 推荐数据结构

```cpp
#pragma once

#include <vector>
#include <random>
#include "Board.h"

namespace match3 {

struct DropMove {
    GridPos from;
    GridPos to;
};

struct FillCell {
    GridPos pos;
    Cell cell;
};

struct GravityResult {
    std::vector<DropMove> drops;
    std::vector<FillCell> fills;
};

class GravityResolver {
public:
    explicit GravityResolver(unsigned int seed = std::random_device{}());

    GravityResult apply(Board& board, int colorCount);

private:
    Cell createRandomNormalCell(int colorCount);

private:
    std::mt19937 rng_;
};

} // namespace match3
```

### 9.4 掉落规则

每一列从底部往上扫描：

```text
1. 找到最下面的可写入空位。
2. 从该空位上方寻找非空、可下落元素。
3. 把元素移动到空位。
4. 顶部剩余空位生成新普通元素。
```

行李箱是否参与掉落要先确定规则。

根据当前开发说明和演示视频，行李箱像是占据格子的障碍物，建议第一版让行李箱不下落。也就是说：

- 普通元素可以下落。
- 空格可以被填充。
- 行李箱作为阻挡物固定在原位。

如果后续要做“行李箱也受重力影响”，再改 `GravityResolver` 即可。

## 10. 特殊道具：SpecialResolver

### 10.1 文件

```text
Classes/Core/SpecialResolver.h
Classes/Core/SpecialResolver.cpp
```

### 10.2 职责

对应开发计划书的任务 5：特殊道具合成与触发。

职责包括：

- 根据特殊道具类型计算影响范围。
- 返回需要清除或击中的坐标集合。
- 不直接播放动画。

### 10.3 推荐接口

```cpp
#pragma once

#include <unordered_set>
#include "Board.h"

namespace match3 {

using CellSet = std::unordered_set<GridPos, GridPosHash>;

class SpecialResolver {
public:
    CellSet resolve(const Board& board, GridPos pos) const;

private:
    CellSet rocketRowEffect(const Board& board, GridPos pos) const;
    CellSet rocketColEffect(const Board& board, GridPos pos) const;
    CellSet rectBombEffect(const Board& board, GridPos pos) const;
    CellSet crossBombEffect(const Board& board, GridPos pos) const;
};

} // namespace match3
```

### 10.4 道具效果

`RocketRow`：

```text
清除所在整行。
```

`RocketCol`：

```text
清除所在整列。
```

`RectBomb`：

```text
清除以自身为中心的 5x5 区域。
边界外坐标忽略。
```

`CrossBomb`：

```text
清除所在整行和整列。
额外随机消除一个行李箱的逻辑可由 GoalTracker 或 Match3Game 统一处理。
```

建议 `SpecialResolver` 只负责计算坐标，不负责真正修改棋盘。真正清除统一放在 `Match3Game` 的 resolve 流程中。

## 11. 道具联动：ComboResolver

### 11.1 文件

```text
Classes/Core/ComboResolver.h
Classes/Core/ComboResolver.cpp
```

### 11.2 职责

对应开发计划书的任务 6：两个特殊道具交换后的组合效果。

职责包括：

- 判断两个特殊道具组合类型。
- 返回组合效果的阶段性结果。
- 为后续扩展其他组合预留统一入口。

### 11.3 推荐接口

```cpp
#pragma once

#include <unordered_set>
#include "Board.h"
#include "SpecialResolver.h"

namespace match3 {

struct ComboResult {
    CellSet firstClear;
    bool requiresGravityBeforeSecond = false;
    CellSet secondClear;
};

class ComboResolver {
public:
    bool canCombo(SpecialType a, SpecialType b) const;
    ComboResult resolve(const Board& board, GridPos a, GridPos b) const;

private:
    ComboResult resolveRocketCross(const Board& board, GridPos rocketPos, GridPos crossPos) const;
};

} // namespace match3
```

### 11.4 火箭 + 十字炸弹规则

开发说明书中明确了 `Rocket + CrossBomb` 的时序：

```text
1. 先触发十字炸弹效果。
2. 执行掉落填充。
3. 再在随机位置触发一次整行 + 整列消除。
```

这个组合不是一次性清除完，因此 `ComboResult` 里需要表达“中间需要先掉落”。

第一版可以只实现这个组合，其余组合返回默认规则或暂不支持。

## 12. 行李箱目标：GoalTracker

### 12.1 文件

```text
Classes/Core/GoalTracker.h
Classes/Core/GoalTracker.cpp
```

### 12.2 职责

对应开发计划书的任务 7：行李箱障碍物收集与关卡目标。

职责包括：

- 保存目标总数和剩余数量。
- 根据清除结果判断哪些行李箱被击中。
- 处理被道具直接波及的行李箱。
- 防止重复计数。
- 判断是否胜利。

### 12.3 推荐接口

```cpp
#pragma once

#include <vector>
#include "Board.h"
#include "SpecialResolver.h"

namespace match3 {

class GoalTracker {
public:
    explicit GoalTracker(int luggageTarget);

    int remaining() const;
    bool isComplete() const;

    std::vector<GridPos> collectHitLuggage(Board& board, const CellSet& clearedCells);
    std::vector<GridPos> collectDirectLuggage(Board& board, const CellSet& affectedCells);

private:
    void decrementBy(int count);

private:
    int luggageTarget_ = 0;
    int luggageRemaining_ = 0;
};

} // namespace match3
```

### 12.4 行李箱击中规则

普通相邻消除：

```text
如果某个普通元素被清除，则检查它的上、下、左、右四邻格。
如果四邻格中有行李箱，则该行李箱被击中并移除。
```

道具波及：

```text
如果道具效果范围直接包含行李箱格子，则行李箱被击中并移除。
```

去重非常重要。例如一个行李箱可能同时与多个被清除格相邻，只能计数一次。

## 13. 总控流程：Match3Game

### 13.1 文件

```text
Classes/Core/Match3Game.h
Classes/Core/Match3Game.cpp
```

### 13.2 职责

`Match3Game` 是 Core 层对外的总入口。

Scene 或 Controller 不应该直接调用 `MatchFinder`、`GravityResolver`、`GoalTracker` 一堆对象，而应该主要通过 `Match3Game` 操作。

职责包括：

- 保存 `Board`。
- 保存当前 `GameState`。
- 接收玩家交换请求。
- 判断交换合法性。
- 驱动匹配、消除、行李箱、掉落、连锁。
- 返回 `GameEvent` 列表给表现层。

### 13.3 推荐接口

```cpp
#pragma once

#include <vector>
#include "Board.h"
#include "BoardInitializer.h"
#include "MatchFinder.h"
#include "GravityResolver.h"
#include "SpecialResolver.h"
#include "ComboResolver.h"
#include "GoalTracker.h"
#include "GameEvent.h"

namespace match3 {

class Match3Game {
public:
    explicit Match3Game(const LevelConfig& config);

    const Board& board() const;
    GameState state() const;
    int remainingLuggage() const;

    std::vector<GameEvent> trySwap(GridPos a, GridPos b);

private:
    bool isSwapAllowed(GridPos a, GridPos b) const;
    bool hasSpecialAt(GridPos pos) const;

    std::vector<GameEvent> resolveAfterValidSwap(GridPos a, GridPos b);
    std::vector<GameEvent> resolveMatchesLoop();
    std::vector<GameEvent> resolveClearCells(const CellSet& cells);

private:
    LevelConfig config_;
    Board board_;
    GameState state_ = GameState::Idle;

    MatchFinder matchFinder_;
    GravityResolver gravityResolver_;
    SpecialResolver specialResolver_;
    ComboResolver comboResolver_;
    GoalTracker goalTracker_;
};

} // namespace match3
```

### 13.4 玩家交换流程

`trySwap(a, b)` 推荐流程：

```text
1. 检查当前状态是否 Idle。
2. 检查 a、b 是否都在棋盘内。
3. 检查 a、b 是否相邻。
4. 检查是否尝试直接交换行李箱。
5. 如果两个格子都是特殊道具，进入 ComboResolver。
6. 如果其中一个是特殊道具，触发 SpecialResolver。
7. 否则先交换，再调用 MatchFinder。
8. 如果没有任何匹配，交换回退，返回 InvalidSwap 事件。
9. 如果有匹配，进入消除和连锁流程。
```

### 13.5 消除连锁流程

有效交换后的循环：

```text
do {
    1. MatchFinder 找到所有匹配。
    2. 根据 MatchGroup 计算清除集合。
    3. 如果需要合成道具，记录 CreateSpecial 事件。
    4. 清除普通格子。
    5. GoalTracker 检查行李箱命中。
    6. GravityResolver 执行掉落和补充。
    7. 记录 DropCells / FillCells 事件。
} while (掉落后还有新匹配);

如果 GoalTracker 完成目标，追加 Win 事件。
```

注意：合成道具所在的 `pivot` 不应该被本轮清除掉。实现时可以先构建 `clearSet`，再从 `clearSet` 里移除所有生成道具的 `pivot`。

## 14. Core 层和表现层如何交互

表现层不应该猜测规则，而应该消费 Core 返回的事件。

示例：

```cpp
auto events = game_.trySwap(from, to);
boardView_->play(events);
goalPanel_->setRemaining(game_.remainingLuggage());
```

事件播放顺序由 `Match3Game` 保证。表现层只需要知道：

- 哪些格子交换。
- 哪些格子消除。
- 哪些格子生成特殊道具。
- 哪些格子掉落。
- 是否胜利。

如果动画是异步播放，`GameScene` 可以先禁用输入，等 `BoardView` 播放完事件队列后再恢复输入。

## 15. 推荐开发顺序

### 阶段 1：只做 Core，无 Cocos 表现

先实现：

```text
Match3Types
BoardConfig
Cell
Board
BoardInitializer
MatchFinder
GravityResolver
GoalTracker
Match3Game
```

这个阶段可以用日志打印棋盘：

```text
R G B Y
G B Y R
...
```

验证：

- 初始化无三连。
- 普通交换合法性正确。
- 三连能被找到。
- 消除后能掉落补充。
- 行李箱相邻命中能计数。

### 阶段 2：接入 GameScene 和 BoardView

把 `HelloWorldScene` 替换为 `GameScene`：

```cpp
auto scene = GameScene::createScene();
```

先只把棋盘画出来，不急着做动画。

### 阶段 3：接输入和动画

实现：

- 点击选中。
- 拖动交换。
- 无效交换回弹。
- 有效交换后刷新棋盘。

### 阶段 4：接特殊道具

实现：

- 4 连生成火箭。
- T 型生成矩形炸弹。
- 2x2 生成十字炸弹。
- 单个道具触发。

### 阶段 5：接道具联动和胜利表现

实现：

- 火箭 + 十字炸弹组合。
- 行李箱目标归零。
- `Great` 结算画面。

## 16. CMake 接入建议

新增 `.cpp` 文件后，需要加入根目录 `CMakeLists.txt` 的 `GAME_SOURCE`。

示例：

```cmake
list(APPEND GAME_SOURCE
     Classes/AppDelegate.cpp
     Classes/Scene/GameScene.cpp
     Classes/Core/Board.cpp
     Classes/Core/BoardInitializer.cpp
     Classes/Core/MatchFinder.cpp
     Classes/Core/GravityResolver.cpp
     Classes/Core/SpecialResolver.cpp
     Classes/Core/ComboResolver.cpp
     Classes/Core/GoalTracker.cpp
     Classes/Core/Match3Game.cpp
     )
```

头文件可以加入 `GAME_HEADER`，方便 IDE 展示：

```cmake
list(APPEND GAME_HEADER
     Classes/Core/Match3Types.h
     Classes/Core/BoardConfig.h
     Classes/Core/Cell.h
     Classes/Core/Board.h
     Classes/Core/BoardInitializer.h
     Classes/Core/MatchFinder.h
     Classes/Core/GravityResolver.h
     Classes/Core/SpecialResolver.h
     Classes/Core/ComboResolver.h
     Classes/Core/GoalTracker.h
     Classes/Core/Match3Game.h
     Classes/Core/GameEvent.h
     )
```

如果 `target_include_directories` 已经包含 `Classes`，则代码里可以这样 include：

```cpp
#include "Core/Match3Game.h"
```

## 17. 面试展示重点

Core 层设计要突出这些点：

1. 数据和表现分离。
2. 棋盘规则可独立测试。
3. 消除、掉落、道具、目标拆成独立模块。
4. `Match3Game` 统一编排流程，避免 Scene 过重。
5. 用事件列表连接 Core 和 Cocos 表现层。
6. 所有坐标统一使用 `row/col`，避免像素坐标污染玩法逻辑。
7. 道具效果统一抽象成坐标集合，便于扩展组合效果。

这套结构适合先完成稳定的玩法内核，再逐步叠加 Cocos 表现和动画。
