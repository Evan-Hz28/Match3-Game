#include "Controller/InputController.h"

#include <cmath>
#include <utility>
#include "Controller/BoardHitTester.h"

USING_NS_CC;

bool InputController::init() {
    if (!Node::init()) {
        return false;
    }

    auto listener = EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);
    listener->onTouchBegan = CC_CALLBACK_2(InputController::onTouchBegan, this);
    listener->onTouchMoved = CC_CALLBACK_2(InputController::onTouchMoved, this);
    listener->onTouchEnded = CC_CALLBACK_2(InputController::onTouchEnded, this);
    listener->onTouchCancelled = CC_CALLBACK_2(InputController::onTouchCancelled, this);

    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
    return true;
}

void InputController::bindBoardView(BoardHitTester* boardView) {
    boardView_ = boardView;
    if (boardView_ == nullptr) {
        clearSelection();
        resetGesture();
    }
}

void InputController::setSwapCallback(SwapCallback callback) {
    swapCallback_ = std::move(callback);
}

void InputController::setInputEnabled(bool enabled) {
    inputEnabled_ = enabled;
    if (!inputEnabled_) {
        clearSelection();
        resetGesture();
    }
}

bool InputController::isInputEnabled() const {
    return inputEnabled_;
}

bool InputController::onTouchBegan(Touch* touch, Event* event) {
    (void)event;

    if (!inputEnabled_ || boardView_ == nullptr) {
        return false;
    }

    match3::GridPos pos;
    if (!tryGetTouchedCell(touch, &pos)) {
        return false;
    }

    touchStartPos_ = pos;
    hasTouchStartPos_ = true;
    touchStartWorld_ = touch->getLocation();
    draggingTriggered_ = false;

    return true;
}

void InputController::onTouchMoved(Touch* touch, Event* event) {
    (void)event;

    if (!inputEnabled_ || !hasTouchStartPos_ || draggingTriggered_) {
        return;
    }

    match3::GridPos target;
    if (!tryBuildSwapByDrag(touch->getLocation() - touchStartWorld_, &target)) {
        return;
    }

    draggingTriggered_ = true;
    clearSelection();
    emitSwap(touchStartPos_, target);
}

void InputController::onTouchEnded(Touch* touch, Event* event) {
    (void)event;

    if (!inputEnabled_) {
        resetGesture();
        return;
    }

    if (!draggingTriggered_) {
        match3::GridPos pos;
        if (tryGetTouchedCell(touch, &pos)) {
            handleTap(pos);
        }
    }

    resetGesture();
}

void InputController::onTouchCancelled(Touch* touch, Event* event) {
    (void)touch;
    (void)event;
    resetGesture();
}

bool InputController::tryGetTouchedCell(Touch* touch, match3::GridPos* outPos) const {
    return boardView_ != nullptr
        && outPos != nullptr
        && boardView_->hitTest(touch->getLocation(), outPos);
}

bool InputController::tryBuildSwapByDrag(const Vec2& delta, match3::GridPos* outTarget) const {
    if (outTarget == nullptr || delta.length() < dragThreshold_) {
        return false;
    }

    match3::GridPos target = touchStartPos_;
    if (std::abs(delta.x) > std::abs(delta.y)) {
        target.col += delta.x > 0.0f ? 1 : -1;
    } else {
        target.row += delta.y > 0.0f ? -1 : 1;
    }

    if (boardView_ != nullptr && !boardView_->isInsideBoard(target)) {
        return false;
    }

    *outTarget = target;
    return true;
}

bool InputController::areAdjacent(match3::GridPos a, match3::GridPos b) const {
    return std::abs(a.row - b.row) + std::abs(a.col - b.col) == 1;
}

void InputController::handleTap(match3::GridPos pos) {
    if (!hasSelectedPos_) {
        selectCell(pos);
        return;
    }

    if (pos == selectedPos_) {
        clearSelection();
        return;
    }

    if (areAdjacent(selectedPos_, pos)) {
        match3::GridPos from = selectedPos_;
        clearSelection();
        emitSwap(from, pos);
        return;
    }

    selectCell(pos);
}

void InputController::selectCell(match3::GridPos pos) {
    clearSelection();
    selectedPos_ = pos;
    hasSelectedPos_ = true;
    if (boardView_ != nullptr) {
        boardView_->setSelectedCell(selectedPos_, true);
    }
}

void InputController::clearSelection() {
    if (hasSelectedPos_ && boardView_ != nullptr) {
        boardView_->setSelectedCell(selectedPos_, false);
    }
    hasSelectedPos_ = false;
}

void InputController::resetGesture() {
    hasTouchStartPos_ = false;
    draggingTriggered_ = false;
}

void InputController::emitSwap(match3::GridPos from, match3::GridPos to) {
    if (swapCallback_) {
        swapCallback_(from, to);
    }
}
