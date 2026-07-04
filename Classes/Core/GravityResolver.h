#pragma once

#include <random>
#include <vector>
#include "Board.h"

namespace match3 {

struct DropMove {
    GridPos from;
    GridPos to;
};

struct FillCell {
    GridPos pos;
    Cell cell;
};

struct GravityResult {
    std::vector<DropMove> drops;
    std::vector<FillCell> fills;
};

class GravityResolver {
public:
    GravityResolver();
    explicit GravityResolver(unsigned int seed);

    GravityResult apply(Board& board, int colorCount);

private:
    Cell createRandomNormalCell(int colorCount);

private:
    std::mt19937 rng_;
};

} // namespace match3
