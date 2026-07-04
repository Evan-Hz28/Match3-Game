#pragma once

#include "cocos2d.h"

class GoalPanel : public cocos2d::Node {
public:
    CREATE_FUNC(GoalPanel);

    bool init() override;

    void setRemaining(int count);
    int remaining() const;

    void playCollectFeedback();

private:
    cocos2d::DrawNode* bg_ = nullptr;
    cocos2d::Sprite* luggageIcon_ = nullptr;
    cocos2d::Label* countLabel_ = nullptr;

    int remaining_ = 0;
};
