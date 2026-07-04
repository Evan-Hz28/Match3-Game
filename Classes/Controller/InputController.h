#pragma once

#include <functional>
#include "cocos2d.h"
#include "Core/Match3Types.h"

class BoardHitTester;

class InputController : public cocos2d::Node {
public:
    using SwapCallback = std::function<void(match3::GridPos from, match3::GridPos to)>;

    CREATE_FUNC(InputController);

    bool init() override;

    void bindBoardView(BoardHitTester* boardView);
    void setSwapCallback(SwapCallback callback);
    void setInputEnabled(bool enabled);
    bool isInputEnabled() const;

private:
    bool onTouchBegan(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchMoved(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchEnded(cocos2d::Touch* touch, cocos2d::Event* event);
    void onTouchCancelled(cocos2d::Touch* touch, cocos2d::Event* event);

    bool tryGetTouchedCell(cocos2d::Touch* touch, match3::GridPos* outPos) const;
    bool tryBuildSwapByDrag(const cocos2d::Vec2& delta, match3::GridPos* outTarget) const;
    bool areAdjacent(match3::GridPos a, match3::GridPos b) const;

    void handleTap(match3::GridPos pos);
    void selectCell(match3::GridPos pos);
    void clearSelection();
    void resetGesture();
    void emitSwap(match3::GridPos from, match3::GridPos to);

private:
    BoardHitTester* boardView_ = nullptr;
    SwapCallback swapCallback_;

    bool inputEnabled_ = true;
    bool draggingTriggered_ = false;

    match3::GridPos selectedPos_;
    bool hasSelectedPos_ = false;

    match3::GridPos touchStartPos_;
    bool hasTouchStartPos_ = false;

    cocos2d::Vec2 touchStartWorld_;
    float dragThreshold_ = 20.0f;
};
