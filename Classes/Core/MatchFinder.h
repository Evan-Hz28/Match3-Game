#pragma once

#include <vector>
#include "Board.h"

namespace match3 {

enum class MatchShape {
    Line3,
    Line4,
    Line5,
    TShape,
    LShape,
    Square2x2,
    Unknown
};

struct MatchGroup {
    std::vector<GridPos> cells;
    MatchShape shape = MatchShape::Unknown;
    SpecialType synthesize = SpecialType::None;
    GridPos pivot;
};

class MatchFinder {
public:
    std::vector<MatchGroup> findMatches(const Board& board) const;

private:
    std::vector<MatchGroup> findLineMatches(const Board& board) const;
    std::vector<MatchGroup> findSquareMatches(const Board& board) const;
};

} // namespace match3
