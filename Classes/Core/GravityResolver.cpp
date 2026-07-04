#include "Core/GravityResolver.h"

#include <algorithm>

namespace match3 {

GravityResolver::GravityResolver()
    : rng_(std::random_device()()) {
}

GravityResolver::GravityResolver(unsigned int seed)
    : rng_(seed) {
}

GravityResult GravityResolver::apply(Board& board, int colorCount) {
    GravityResult result;

    for (int col = 0; col < board.cols(); ++col) {
        int writeRow = board.rows() - 1;
        while (writeRow >= 0) {
            GridPos writePos{writeRow, col};
            if (board.cellAt(writePos).isLuggage()) {
                --writeRow;
                continue;
            }

            if (!board.cellAt(writePos).isEmpty()) {
                --writeRow;
                continue;
            }

            int readRow = writeRow - 1;
            while (readRow >= 0) {
                GridPos readPos{readRow, col};
                if (board.cellAt(readPos).isLuggage()) {
                    break;
                }
                if (!board.cellAt(readPos).isEmpty()) {
                    break;
                }
                --readRow;
            }

            if (readRow >= 0 && !board.cellAt(GridPos{readRow, col}).isLuggage()) {
                GridPos readPos{readRow, col};
                board.setCell(writePos, board.cellAt(readPos));
                board.clearCell(readPos);
                result.drops.push_back(DropMove{readPos, writePos});
                --writeRow;
            } else {
                int fillRow = writeRow;
                while (fillRow >= 0 && !board.cellAt(GridPos{fillRow, col}).isLuggage()) {
                    GridPos fillPos{fillRow, col};
                    if (board.cellAt(fillPos).isEmpty()) {
                        Cell cell = createRandomNormalCell(colorCount);
                        board.setCell(fillPos, cell);
                        result.fills.push_back(FillCell{fillPos, cell});
                    }
                    --fillRow;
                }
                writeRow = fillRow;
            }
        }
    }

    return result;
}

Cell GravityResolver::createRandomNormalCell(int colorCount) {
    int safeCount = std::max(1, std::min(colorCount, 5));
    std::uniform_int_distribution<int> dist(1, safeCount);

    Cell cell;
    cell.kind = CellKind::Normal;
    cell.color = static_cast<CellColor>(dist(rng_));
    return cell;
}

} // namespace match3
