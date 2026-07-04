#include "Core/BoardInitializer.h"

#include <algorithm>

namespace match3 {

namespace {

Cell makeNormal(CellColor color) {
    Cell cell;
    cell.kind = CellKind::Normal;
    cell.color = color;
    return cell;
}

Cell makeLuggage() {
    Cell cell;
    cell.kind = CellKind::Luggage;
    return cell;
}

bool hasNormalColor(const Board& board, GridPos pos, CellColor color) {
    return board.isInside(pos)
        && board.cellAt(pos).isNormal()
        && board.cellAt(pos).color == color;
}

} // namespace

BoardInitializer::BoardInitializer()
    : rng_(std::random_device()()) {
}

BoardInitializer::BoardInitializer(unsigned int seed)
    : rng_(seed) {
}

Board BoardInitializer::createBoard(const LevelConfig& config) {
    Board board(config.board);

    for (GridPos pos : config.initialLuggage) {
        if (board.isInside(pos)) {
            board.setCell(pos, makeLuggage());
        }
    }

    for (int row = 0; row < board.rows(); ++row) {
        for (int col = 0; col < board.cols(); ++col) {
            GridPos pos{row, col};
            if (!board.cellAt(pos).isEmpty()) {
                continue;
            }

            board.setCell(pos, makeNormal(pickColorWithoutInitialMatch(
                board,
                pos,
                config.board.colorCount)));
        }
    }

    return board;
}

CellColor BoardInitializer::pickColorWithoutInitialMatch(const Board& board, GridPos pos, int colorCount) {
    const int attempts = std::max(colorCount * 3, 8);
    for (int i = 0; i < attempts; ++i) {
        CellColor color = randomColor(colorCount);
        bool horizontal = hasNormalColor(board, GridPos{pos.row, pos.col - 1}, color)
            && hasNormalColor(board, GridPos{pos.row, pos.col - 2}, color);
        bool vertical = hasNormalColor(board, GridPos{pos.row - 1, pos.col}, color)
            && hasNormalColor(board, GridPos{pos.row - 2, pos.col}, color);
        if (!horizontal && !vertical) {
            return color;
        }
    }

    return randomColor(colorCount);
}

CellColor BoardInitializer::randomColor(int colorCount) {
    int safeCount = std::max(1, std::min(colorCount, 5));
    std::uniform_int_distribution<int> dist(1, safeCount);
    return static_cast<CellColor>(dist(rng_));
}

} // namespace match3
