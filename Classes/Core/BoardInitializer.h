#pragma once

#include <random>
#include "Board.h"
#include "BoardConfig.h"

namespace match3 {

class BoardInitializer {
public:
    BoardInitializer();
    explicit BoardInitializer(unsigned int seed);

    Board createBoard(const LevelConfig& config);

private:
    CellColor pickColorWithoutInitialMatch(const Board& board, GridPos pos, int colorCount);
    CellColor randomColor(int colorCount);

private:
    std::mt19937 rng_;
};

} // namespace match3
