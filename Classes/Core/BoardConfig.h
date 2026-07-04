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
