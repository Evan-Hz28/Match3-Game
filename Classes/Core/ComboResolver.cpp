#include "Core/ComboResolver.h"

namespace match3 {

namespace {

bool isRocket(SpecialType type) {
    return type == SpecialType::RocketRow || type == SpecialType::RocketCol;
}

bool isRocketCross(SpecialType a, SpecialType b) {
    return (isRocket(a) && b == SpecialType::CrossBomb)
        || (a == SpecialType::CrossBomb && isRocket(b));
}

} // namespace

bool ComboResolver::canCombo(SpecialType a, SpecialType b) const {
    return a != SpecialType::None
        && b != SpecialType::None
        && isRocketCross(a, b);
}

ComboResult ComboResolver::resolve(const Board& board, GridPos a, GridPos b) const {
    SpecialType specialA = board.cellAt(a).special;
    SpecialType specialB = board.cellAt(b).special;
    if (!canCombo(specialA, specialB)) {
        return ComboResult();
    }

    if (isRocket(specialA)) {
        return resolveRocketCross(board, a, b);
    }
    return resolveRocketCross(board, b, a);
}

ComboResult ComboResolver::resolveRocketCross(const Board& board, GridPos rocketPos, GridPos crossPos) const {
    (void)rocketPos;

    ComboResult result;
    for (int col = 0; col < board.cols(); ++col) {
        result.firstClear.insert(GridPos{crossPos.row, col});
    }
    for (int row = 0; row < board.rows(); ++row) {
        result.firstClear.insert(GridPos{row, crossPos.col});
    }
    result.requiresGravityBeforeSecond = true;
    return result;
}

} // namespace match3
