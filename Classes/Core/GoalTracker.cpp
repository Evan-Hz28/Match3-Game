#include "Core/GoalTracker.h"

#include <algorithm>
#include <array>
#include <unordered_set>

namespace match3 {

GoalTracker::GoalTracker(int luggageTarget)
    : luggageTarget_(luggageTarget),
      luggageRemaining_(luggageTarget) {
}

int GoalTracker::remaining() const {
    return luggageRemaining_;
}

bool GoalTracker::isComplete() const {
    return luggageRemaining_ <= 0;
}

std::vector<GridPos> GoalTracker::collectHitLuggage(Board& board, const CellSet& clearedCells) {
    static const std::array<GridPos, 4> dirs = {{
        GridPos{-1, 0},
        GridPos{1, 0},
        GridPos{0, -1},
        GridPos{0, 1}
    }};

    std::unordered_set<GridPos, GridPosHash> hits;
    for (GridPos pos : clearedCells) {
        for (GridPos dir : dirs) {
            GridPos neighbor{pos.row + dir.row, pos.col + dir.col};
            if (board.isInside(neighbor) && board.cellAt(neighbor).isLuggage()) {
                hits.insert(neighbor);
            }
        }
    }

    std::vector<GridPos> result(hits.begin(), hits.end());
    for (GridPos pos : result) {
        board.clearCell(pos);
    }
    decrementBy(static_cast<int>(result.size()));
    return result;
}

std::vector<GridPos> GoalTracker::collectDirectLuggage(Board& board, const CellSet& affectedCells) {
    std::vector<GridPos> result;
    for (GridPos pos : affectedCells) {
        if (board.isInside(pos) && board.cellAt(pos).isLuggage()) {
            result.push_back(pos);
        }
    }

    std::sort(result.begin(), result.end(), [](GridPos a, GridPos b) {
        if (a.row != b.row) {
            return a.row < b.row;
        }
        return a.col < b.col;
    });
    result.erase(std::unique(result.begin(), result.end()), result.end());

    for (GridPos pos : result) {
        board.clearCell(pos);
    }
    decrementBy(static_cast<int>(result.size()));
    return result;
}

void GoalTracker::decrementBy(int count) {
    luggageRemaining_ = std::max(0, luggageRemaining_ - count);
}

} // namespace match3
