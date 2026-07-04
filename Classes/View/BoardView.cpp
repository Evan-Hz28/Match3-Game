#include "View/BoardView.h"

#include <cmath>
#include "View/TileView.h"

USING_NS_CC;

bool BoardView::init() {
    if (!Node::init()) {
        return false;
    }

    boardOrigin_ = Vec2::ZERO;
    return true;
}

void BoardView::setup(const match3::Board& board) {
    rows_ = board.rows();
    cols_ = board.cols();
    setContentSize(boardSize());
    createTiles(board);
}

void BoardView::refresh(const match3::Board& board) {
    if (rows_ != board.rows() || cols_ != board.cols() || tiles_.empty()) {
        setup(board);
        return;
    }

    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            refreshCell(board, match3::GridPos{row, col});
        }
    }
}

void BoardView::refreshCell(const match3::Board& board, match3::GridPos pos) {
    TileView* tile = tileAt(pos);
    if (tile == nullptr || !board.isInside(pos)) {
        return;
    }

    tile->setCell(board.cellAt(pos));
    tile->setPosition(positionForCell(pos));
}

bool BoardView::hitTest(const Vec2& worldPos, match3::GridPos* outPos) const {
    if (outPos == nullptr || rows_ <= 0 || cols_ <= 0) {
        return false;
    }

    const Vec2 local = convertToNodeSpace(worldPos);
    const float x = local.x - boardOrigin_.x;
    const float y = local.y - boardOrigin_.y;
    if (x < 0.0f || y < 0.0f || x >= cols_ * cellSize_ || y >= rows_ * cellSize_) {
        return false;
    }

    const int col = static_cast<int>(std::floor(x / cellSize_));
    const int rowFromBottom = static_cast<int>(std::floor(y / cellSize_));
    const int row = rows_ - 1 - rowFromBottom;
    match3::GridPos pos{row, col};
    if (!isInsideBoard(pos)) {
        return false;
    }

    *outPos = pos;
    return true;
}

bool BoardView::isInsideBoard(match3::GridPos pos) const {
    return pos.row >= 0 && pos.row < rows_ && pos.col >= 0 && pos.col < cols_;
}

void BoardView::setSelectedCell(match3::GridPos pos, bool selected) {
    TileView* tile = tileAt(pos);
    if (tile != nullptr) {
        tile->setSelected(selected);
    }
}

Vec2 BoardView::positionForCell(match3::GridPos pos) const {
    const float x = boardOrigin_.x + (pos.col + 0.5f) * cellSize_;
    const float y = boardOrigin_.y + (rows_ - pos.row - 0.5f) * cellSize_;
    return Vec2(x, y);
}

Size BoardView::boardSize() const {
    return Size(cols_ * cellSize_, rows_ * cellSize_);
}

void BoardView::playEvents(
    const std::vector<match3::GameEvent>& events,
    const match3::Board& finalBoard,
    const std::function<void()>& onFinished) {
    applyEventsImmediately(events, finalBoard);
    runAction(Sequence::create(
        DelayTime::create(0.08f),
        CallFunc::create([onFinished]() {
            if (onFinished) {
                onFinished();
            }
        }),
        nullptr));
}

void BoardView::applyEventsImmediately(
    const std::vector<match3::GameEvent>& events,
    const match3::Board& finalBoard) {
    refresh(finalBoard);

    for (const match3::GameEvent& event : events) {
        switch (event.type) {
        case match3::GameEventType::InvalidSwap:
            playCellFeedback({event.from, event.to});
            break;
        case match3::GameEventType::ClearCells:
        case match3::GameEventType::HitLuggage:
        case match3::GameEventType::CreateSpecial:
        case match3::GameEventType::TriggerSpecial:
        case match3::GameEventType::TriggerCombo:
        case match3::GameEventType::DropCells:
        case match3::GameEventType::FillCells:
            playCellFeedback(event.cells);
            break;
        case match3::GameEventType::Swap:
        case match3::GameEventType::Win:
            break;
        }
    }
}

void BoardView::createTiles(const match3::Board& board) {
    clearTiles();
    drawBoardBackground();

    tiles_.assign(rows_, std::vector<TileView*>(cols_, nullptr));
    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            match3::GridPos pos{row, col};
            TileView* tile = TileView::create();
            tile->setVisualSize(cellSize_ * 0.86f);
            tile->setCell(board.cellAt(pos));
            tile->setPosition(positionForCell(pos));
            addChild(tile, 1);
            tiles_[row][col] = tile;
        }
    }
}

void BoardView::clearTiles() {
    removeAllChildren();
    backgroundNode_ = nullptr;
    tiles_.clear();
}

void BoardView::drawBoardBackground() {
    backgroundNode_ = DrawNode::create();
    addChild(backgroundNode_, 0);

    for (int row = 0; row < rows_; ++row) {
        for (int col = 0; col < cols_; ++col) {
            const float left = boardOrigin_.x + col * cellSize_;
            const float bottom = boardOrigin_.y + (rows_ - row - 1) * cellSize_;
            const bool even = ((row + col) % 2) == 0;
            const Color4F color = even
                ? Color4F(0.16f, 0.28f, 0.36f, 0.72f)
                : Color4F(0.12f, 0.23f, 0.31f, 0.72f);
            backgroundNode_->drawSolidRect(
                Vec2(left + 1.0f, bottom + 1.0f),
                Vec2(left + cellSize_ - 1.0f, bottom + cellSize_ - 1.0f),
                color);
        }
    }
}

TileView* BoardView::tileAt(match3::GridPos pos) const {
    if (!isInsideBoard(pos) || tiles_.empty()) {
        return nullptr;
    }
    return tiles_[pos.row][pos.col];
}

void BoardView::playCellFeedback(const std::vector<match3::GridPos>& cells) {
    for (match3::GridPos pos : cells) {
        TileView* tile = tileAt(pos);
        if (tile != nullptr) {
            tile->playHit();
        }
    }
}
