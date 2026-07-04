#pragma once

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
