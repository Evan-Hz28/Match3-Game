#pragma once

#include <vector>
#include "Board.h"
#include "SpecialResolver.h"

namespace match3 {

class GoalTracker {
public:
    explicit GoalTracker(int luggageTarget);

    int remaining() const;
    bool isComplete() const;

    std::vector<GridPos> collectHitLuggage(Board& board, const CellSet& clearedCells);
    std::vector<GridPos> collectDirectLuggage(Board& board, const CellSet& affectedCells);

private:
    void decrementBy(int count);

private:
    int luggageTarget_ = 0;
    int luggageRemaining_ = 0;
};

} // namespace match3
