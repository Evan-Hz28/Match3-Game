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
