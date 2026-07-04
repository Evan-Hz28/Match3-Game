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
    GameEventType type = GameEventType::Swap;
    std::vector<GridPos> cells;
    GridPos from;
    GridPos to;
    SpecialType special = SpecialType::None;
};

} // namespace match3
