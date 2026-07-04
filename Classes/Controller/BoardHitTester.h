#pragma once

#include "cocos2d.h"
#include "Core/Match3Types.h"

class BoardHitTester {
public:
    virtual ~BoardHitTester() = default;

    virtual bool hitTest(const cocos2d::Vec2& worldPos, match3::GridPos* outPos) const = 0;

    virtual bool isInsideBoard(match3::GridPos pos) const {
        (void)pos;
        return true;
    }

    virtual void setSelectedCell(match3::GridPos pos, bool selected) {
        (void)pos;
        (void)selected;
    }
};
