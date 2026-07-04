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

    GridPos() = default;

    GridPos(int rowValue, int colValue)
        : row(rowValue),
          col(colValue) {
    }

    bool operator==(const GridPos& other) const {
        return row == other.row && col == other.col;
    }

    bool operator!=(const GridPos& other) const {
        return !(*this == other);
    }
};

struct GridPosHash {
    std::size_t operator()(const GridPos& pos) const {
        return static_cast<std::size_t>(pos.row * 73856093)
             ^ static_cast<std::size_t>(pos.col * 19349663);
    }
};

} // namespace match3
