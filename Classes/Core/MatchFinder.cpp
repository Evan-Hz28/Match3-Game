#include "Core/MatchFinder.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace match3 {

namespace {

struct LineRun {
    std::vector<GridPos> cells;
    bool horizontal = true;
};

bool canMatchCell(const Cell& cell) {
    return cell.isNormal() && cell.color != CellColor::None;
}

bool sameMatchColor(const Cell& a, const Cell& b) {
    return canMatchCell(a) && canMatchCell(b) && a.color == b.color;
}

bool containsPos(const std::vector<GridPos>& cells, GridPos pos) {
    return std::find(cells.begin(), cells.end(), pos) != cells.end();
}

class DisjointSet {
public:
    explicit DisjointSet(int count) : parent_(count), rank_(count, 0) {
        for (int i = 0; i < count; ++i) {
            parent_[i] = i;
        }
    }

    int find(int value) {
        if (parent_[value] != value) {
            parent_[value] = find(parent_[value]);
        }
        return parent_[value];
    }

    void unite(int a, int b) {
        int rootA = find(a);
        int rootB = find(b);
        if (rootA == rootB) {
            return;
        }
        if (rank_[rootA] < rank_[rootB]) {
            parent_[rootA] = rootB;
        } else if (rank_[rootA] > rank_[rootB]) {
            parent_[rootB] = rootA;
        } else {
            parent_[rootB] = rootA;
            ++rank_[rootA];
        }
    }

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
};

std::vector<LineRun> collectLineRuns(const Board& board) {
    std::vector<LineRun> runs;

    for (int row = 0; row < board.rows(); ++row) {
        int col = 0;
        while (col < board.cols()) {
            GridPos start{row, col};
            if (!canMatchCell(board.cellAt(start))) {
                ++col;
                continue;
            }

            int end = col + 1;
            while (end < board.cols()
                && sameMatchColor(board.cellAt(start), board.cellAt(GridPos{row, end}))) {
                ++end;
            }

            if (end - col >= 3) {
                LineRun run;
                run.horizontal = true;
                for (int c = col; c < end; ++c) {
                    run.cells.push_back(GridPos{row, c});
                }
                runs.push_back(run);
            }
            col = end;
        }
    }

    for (int col = 0; col < board.cols(); ++col) {
        int row = 0;
        while (row < board.rows()) {
            GridPos start{row, col};
            if (!canMatchCell(board.cellAt(start))) {
                ++row;
                continue;
            }

            int end = row + 1;
            while (end < board.rows()
                && sameMatchColor(board.cellAt(start), board.cellAt(GridPos{end, col}))) {
                ++end;
            }

            if (end - row >= 3) {
                LineRun run;
                run.horizontal = false;
                for (int r = row; r < end; ++r) {
                    run.cells.push_back(GridPos{r, col});
                }
                runs.push_back(run);
            }
            row = end;
        }
    }

    return runs;
}

SpecialType synthesizeForLine(const LineRun& run) {
    if (run.cells.size() == 4) {
        return run.horizontal ? SpecialType::RocketCol : SpecialType::RocketRow;
    }
    return SpecialType::None;
}

MatchShape shapeForLineLength(std::size_t length) {
    if (length == 3) {
        return MatchShape::Line3;
    }
    if (length == 4) {
        return MatchShape::Line4;
    }
    if (length >= 5) {
        return MatchShape::Line5;
    }
    return MatchShape::Unknown;
}

} // namespace

std::vector<MatchGroup> MatchFinder::findMatches(const Board& board) const {
    std::vector<MatchGroup> groups = findLineMatches(board);
    std::vector<MatchGroup> squares = findSquareMatches(board);
    groups.insert(groups.end(), squares.begin(), squares.end());
    return groups;
}

std::vector<MatchGroup> MatchFinder::findLineMatches(const Board& board) const {
    std::vector<LineRun> runs = collectLineRuns(board);
    if (runs.empty()) {
        return {};
    }

    DisjointSet set(static_cast<int>(runs.size()));
    for (int i = 0; i < static_cast<int>(runs.size()); ++i) {
        for (int j = i + 1; j < static_cast<int>(runs.size()); ++j) {
            for (GridPos pos : runs[i].cells) {
                if (containsPos(runs[j].cells, pos)) {
                    set.unite(i, j);
                    break;
                }
            }
        }
    }

    std::unordered_map<int, std::vector<int>> components;
    for (int i = 0; i < static_cast<int>(runs.size()); ++i) {
        components[set.find(i)].push_back(i);
    }

    std::vector<MatchGroup> groups;
    for (const auto& item : components) {
        const std::vector<int>& indexes = item.second;
        std::unordered_set<GridPos, GridPosHash> uniqueCells;
        bool hasHorizontal = false;
        bool hasVertical = false;
        GridPos pivot = runs[indexes.front()].cells.front();

        for (int index : indexes) {
            hasHorizontal = hasHorizontal || runs[index].horizontal;
            hasVertical = hasVertical || !runs[index].horizontal;
            for (GridPos pos : runs[index].cells) {
                uniqueCells.insert(pos);
            }
        }

        if (hasHorizontal && hasVertical) {
            for (int hIndex : indexes) {
                if (!runs[hIndex].horizontal) {
                    continue;
                }
                for (int vIndex : indexes) {
                    if (runs[vIndex].horizontal) {
                        continue;
                    }
                    for (GridPos pos : runs[hIndex].cells) {
                        if (containsPos(runs[vIndex].cells, pos)) {
                            pivot = pos;
                            break;
                        }
                    }
                }
            }
        }

        MatchGroup group;
        group.cells.assign(uniqueCells.begin(), uniqueCells.end());
        group.pivot = pivot;

        if (hasHorizontal && hasVertical) {
            group.shape = MatchShape::TShape;
            group.synthesize = SpecialType::RectBomb;
        } else if (indexes.size() == 1) {
            const LineRun& run = runs[indexes.front()];
            group.shape = shapeForLineLength(run.cells.size());
            group.synthesize = synthesizeForLine(run);
        }

        groups.push_back(group);
    }

    return groups;
}

std::vector<MatchGroup> MatchFinder::findSquareMatches(const Board& board) const {
    std::vector<MatchGroup> groups;
    for (int row = 0; row + 1 < board.rows(); ++row) {
        for (int col = 0; col + 1 < board.cols(); ++col) {
            GridPos a{row, col};
            GridPos b{row, col + 1};
            GridPos c{row + 1, col};
            GridPos d{row + 1, col + 1};
            const Cell& cell = board.cellAt(a);
            if (!canMatchCell(cell)) {
                continue;
            }

            if (sameMatchColor(cell, board.cellAt(b))
                && sameMatchColor(cell, board.cellAt(c))
                && sameMatchColor(cell, board.cellAt(d))) {
                MatchGroup group;
                group.cells = {a, b, c, d};
                group.shape = MatchShape::Square2x2;
                group.synthesize = SpecialType::CrossBomb;
                group.pivot = a;
                groups.push_back(group);
            }
        }
    }
    return groups;
}

} // namespace match3
