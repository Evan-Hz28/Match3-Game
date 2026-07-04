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
