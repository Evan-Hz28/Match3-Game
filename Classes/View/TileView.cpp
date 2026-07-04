#include "View/TileView.h"

#include <algorithm>
#include <utility>

USING_NS_CC;

namespace {

void ensureSpriteFramesLoaded() {
    static bool loaded = false;
    if (loaded) {
        return;
    }

    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("textures/img_ig_candy.plist");
    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("textures/img_game_common.plist");
    loaded = true;
}

} // namespace

bool TileView::init() {
    if (!Node::init()) {
        return false;
    }

    ensureSpriteFramesLoaded();

    selectionNode_ = DrawNode::create();
    selectionNode_->setVisible(false);
    addChild(selectionNode_, 0);

    baseSprite_ = Sprite::create();
    addChild(baseSprite_, 1);

    specialSprite_ = Sprite::create();
    specialSprite_->setVisible(false);
    addChild(specialSprite_, 2);

    updateSelectionVisual();
    return true;
}

void TileView::setCell(const match3::Cell& cell) {
    cell_ = cell;
    updateVisual();
}

void TileView::setSelected(bool selected) {
    selected_ = selected;
    if (selectionNode_ != nullptr) {
        selectionNode_->setVisible(selected_);
    }
}

void TileView::setVisualSize(float size) {
    visualSize_ = size;
    updateSelectionVisual();
    updateVisual();
}

void TileView::playSpawn() {
    stopAllActions();
    setScale(0.15f);
    setOpacity(255);
    runAction(EaseBackOut::create(ScaleTo::create(0.18f, 1.0f)));
}

void TileView::playClear(const std::function<void()>& onFinished) {
    stopAllActions();
    runAction(Sequence::create(
        Spawn::create(
            ScaleTo::create(0.12f, 0.0f),
            FadeOut::create(0.12f),
            nullptr),
        CallFunc::create([this, onFinished]() {
            setScale(1.0f);
            setOpacity(255);
            if (onFinished) {
                onFinished();
            }
        }),
        nullptr));
}

void TileView::playHit() {
    stopAllActions();
    setScale(1.0f);
    runAction(Sequence::create(
        ScaleTo::create(0.06f, 1.14f),
        ScaleTo::create(0.08f, 1.0f),
        nullptr));
}

void TileView::updateVisual() {
    if (baseSprite_ == nullptr || specialSprite_ == nullptr) {
        return;
    }

    const std::string baseTexture = textureForCell(cell_);
    if (baseTexture.empty()) {
        baseSprite_->setVisible(false);
        specialSprite_->setVisible(false);
        return;
    }

    SpriteFrame* baseFrame = SpriteFrameCache::getInstance()->getSpriteFrameByName(baseTexture);
    if (baseFrame == nullptr) {
        baseSprite_->setVisible(false);
        specialSprite_->setVisible(false);
        return;
    }

    baseSprite_->setSpriteFrame(baseFrame);
    baseSprite_->setVisible(true);
    baseSprite_->setOpacity(255);
    scaleSpriteToVisualSize(baseSprite_);

    const std::string specialTexture = textureForSpecial(cell_.special);
    if (!specialTexture.empty() && !cell_.isEmpty() && cell_.color != match3::CellColor::None) {
        SpriteFrame* specialFrame = SpriteFrameCache::getInstance()->getSpriteFrameByName(specialTexture);
        if (specialFrame != nullptr) {
            specialSprite_->setSpriteFrame(specialFrame);
            specialSprite_->setVisible(true);
            scaleSpriteToVisualSize(specialSprite_, 0.62f);
            return;
        }
    }

    specialSprite_->setVisible(false);
}

void TileView::updateSelectionVisual() {
    if (selectionNode_ == nullptr) {
        return;
    }

    selectionNode_->clear();
    const float half = visualSize_ * 0.58f;
    selectionNode_->drawSolidRect(
        Vec2(-half, -half),
        Vec2(half, half),
        Color4F(1.0f, 0.96f, 0.35f, 0.28f));
}

void TileView::scaleSpriteToVisualSize(Sprite* sprite, float scaleMultiplier) {
    if (sprite == nullptr) {
        return;
    }

    const Size size = sprite->getContentSize();
    const float longestSide = std::max(size.width, size.height);
    if (longestSide <= 0.0f) {
        return;
    }

    sprite->setScale((visualSize_ * scaleMultiplier) / longestSide);
}

std::string TileView::textureForCell(const match3::Cell& cell) const {
    if (cell.isEmpty()) {
        return "";
    }

    if (cell.hasSpecial() && cell.color == match3::CellColor::None) {
        return textureForSpecial(cell.special);
    }

    if (cell.isLuggage()) {
        return "goal_suitcase.png";
    }

    switch (cell.color) {
    case match3::CellColor::Red:
        return "candy_1_1_1.png";
    case match3::CellColor::Yellow:
        return "candy_1_2_1.png";
    case match3::CellColor::Blue:
        return "candy_1_3_1.png";
    case match3::CellColor::Green:
        return "candy_1_4_1.png";
    case match3::CellColor::Cyan:
        return "candy_1_5_1.png";
    case match3::CellColor::None:
        return "";
    }

    return "";
}

std::string TileView::textureForSpecial(match3::SpecialType special) const {
    switch (special) {
    case match3::SpecialType::RocketRow:
    case match3::SpecialType::RocketCol:
        return "boost_candy_hv.png";
    case match3::SpecialType::RectBomb:
        return "boost_candy_bomb.png";
    case match3::SpecialType::CrossBomb:
        return "boost_candy_rainbow.png";
    case match3::SpecialType::None:
        return "";
    }

    return "";
}
