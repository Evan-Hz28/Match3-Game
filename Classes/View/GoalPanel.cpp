#include "View/GoalPanel.h"

#include <algorithm>
#include <string>

USING_NS_CC;

bool GoalPanel::init() {
    if (!Node::init()) {
        return false;
    }

    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("textures/img_game_common.plist");

    setContentSize(Size(148.0f, 48.0f));

    bg_ = DrawNode::create();
    bg_->drawSolidRect(Vec2(-74.0f, -24.0f), Vec2(74.0f, 24.0f), Color4F(0.05f, 0.12f, 0.18f, 0.82f));
    addChild(bg_, 0);

    luggageIcon_ = Sprite::createWithSpriteFrameName("goal_suitcase.png");
    if (luggageIcon_ != nullptr) {
        const Size iconSize = luggageIcon_->getContentSize();
        const float longestSide = std::max(iconSize.width, iconSize.height);
        if (longestSide > 0.0f) {
            luggageIcon_->setScale(30.0f / longestSide);
        }
        luggageIcon_->setPosition(Vec2(-38.0f, 0.0f));
        addChild(luggageIcon_, 1);
    }

    countLabel_ = Label::createWithSystemFont("0", "Arial", 22);
    countLabel_->setTextColor(Color4B::WHITE);
    countLabel_->setPosition(Vec2(24.0f, 0.0f));
    addChild(countLabel_, 1);

    return true;
}

void GoalPanel::setRemaining(int count) {
    remaining_ = count;
    if (countLabel_ != nullptr) {
        countLabel_->setString(std::to_string(remaining_));
    }
}

int GoalPanel::remaining() const {
    return remaining_;
}

void GoalPanel::playCollectFeedback() {
    stopAllActions();
    setScale(1.0f);
    runAction(Sequence::create(
        ScaleTo::create(0.08f, 1.12f),
        ScaleTo::create(0.10f, 1.0f),
        nullptr));
}
