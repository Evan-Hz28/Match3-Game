#include "Core/SpecialResolver.h"

namespace match3 {

CellSet SpecialResolver::resolve(const Board& board, GridPos pos) const {
    if (!board.isInside(pos)) {
        return {};
    }

    switch (board.cellAt(pos).special) {
    case SpecialType::RocketRow:
        return rocketRowEffect(board, pos);
    case SpecialType::RocketCol:
        return rocketColEffect(board, pos);
    case SpecialType::RectBomb:
        return rectBombEffect(board, pos);
    case SpecialType::CrossBomb:
        return crossBombEffect(board, pos);
    case SpecialType::None:
        return {};
    }

    return {};
}

CellSet SpecialResolver::rocketRowEffect(const Board& board, GridPos pos) const {
    CellSet result;
    for (int col = 0; col < board.cols(); ++col) {
        result.insert(GridPos{pos.row, col});
    }
    return result;
}

CellSet SpecialResolver::rocketColEffect(const Board& board, GridPos pos) const {
    CellSet result;
    for (int row = 0; row < board.rows(); ++row) {
        result.insert(GridPos{row, pos.col});
    }
    return result;
}

CellSet SpecialResolver::rectBombEffect(const Board& board, GridPos pos) const {
    CellSet result;
    for (int row = pos.row - 2; row <= pos.row + 2; ++row) {
        for (int col = pos.col - 2; col <= pos.col + 2; ++col) {
            GridPos current{row, col};
            if (board.isInside(current)) {
                result.insert(current);
            }
        }
    }
    return result;
}

CellSet SpecialResolver::crossBombEffect(const Board& board, GridPos pos) const {
    CellSet result;
    for (int col = 0; col < board.cols(); ++col) {
        result.insert(GridPos{pos.row, col});
    }
    for (int row = 0; row < board.rows(); ++row) {
        result.insert(GridPos{row, pos.col});
    }
    return result;
}

} // namespace match3
