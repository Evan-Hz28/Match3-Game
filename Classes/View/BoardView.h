#pragma once

#include <functional>
#include <vector>
#include "cocos2d.h"
#include "Controller/BoardHitTester.h"
#include "Core/Board.h"
#include "Core/GameEvent.h"

class TileView;

class BoardView : public cocos2d::Node, public BoardHitTester {
public:
    CREATE_FUNC(BoardView);

    bool init() override;

    void setup(const match3::Board& board);
    void refresh(const match3::Board& board);
    void refreshCell(const match3::Board& board, match3::GridPos pos);

    bool hitTest(const cocos2d::Vec2& worldPos, match3::GridPos* outPos) const override;
    bool isInsideBoard(match3::GridPos pos) const override;
    void setSelectedCell(match3::GridPos pos, bool selected) override;

    cocos2d::Vec2 positionForCell(match3::GridPos pos) const;
    cocos2d::Size boardSize() const;

    void playEvents(
        const std::vector<match3::GameEvent>& events,
        const match3::Board& finalBoard,
        const std::function<void()>& onFinished);

    void applyEventsImmediately(
        const std::vector<match3::GameEvent>& events,
        const match3::Board& finalBoard);

private:
    void createTiles(const match3::Board& board);
    void clearTiles();
    void drawBoardBackground();

    TileView* tileAt(match3::GridPos pos) const;
    void playCellFeedback(const std::vector<match3::GridPos>& cells);

private:
    int rows_ = 0;
    int cols_ = 0;
    float cellSize_ = 56.0f;
    cocos2d::Vec2 boardOrigin_;

    cocos2d::DrawNode* backgroundNode_ = nullptr;
    std::vector<std::vector<TileView*>> tiles_;
};
