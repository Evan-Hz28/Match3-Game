#include "Core/Board.h"

#include <cassert>
#include <cstdlib>
#include <utility>

namespace match3 {

Board::Board(BoardConfig config)
    : config_(config),
      cells_(config.rows, std::vector<Cell>(config.cols)) {
}

int Board::rows() const {
    return config_.rows;
}

int Board::cols() const {
    return config_.cols;
}

bool Board::isInside(GridPos pos) const {
    return pos.row >= 0 && pos.row < rows()
        && pos.col >= 0 && pos.col < cols();
}

bool Board::areAdjacent(GridPos a, GridPos b) const {
    return isInside(a)
        && isInside(b)
        && std::abs(a.row - b.row) + std::abs(a.col - b.col) == 1;
}

const Cell& Board::cellAt(GridPos pos) const {
    assert(isInside(pos));
    return cells_[pos.row][pos.col];
}

Cell& Board::cellAt(GridPos pos) {
    assert(isInside(pos));
    return cells_[pos.row][pos.col];
}

void Board::setCell(GridPos pos, const Cell& cell) {
    assert(isInside(pos));
    cells_[pos.row][pos.col] = cell;
}

void Board::clearCell(GridPos pos) {
    assert(isInside(pos));
    cells_[pos.row][pos.col] = Cell();
}

void Board::swapCells(GridPos a, GridPos b) {
    assert(isInside(a));
    assert(isInside(b));
    std::swap(cells_[a.row][a.col], cells_[b.row][b.col]);
}

} // namespace match3
