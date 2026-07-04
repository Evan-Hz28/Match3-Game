#pragma once

#include <functional>
#include <string>
#include "cocos2d.h"
#include "Core/Cell.h"

class TileView : public cocos2d::Node {
public:
    CREATE_FUNC(TileView);

    bool init() override;

    void setCell(const match3::Cell& cell);
    void setSelected(bool selected);
    void setVisualSize(float size);

    void playSpawn();
    void playClear(const std::function<void()>& onFinished = nullptr);
    void playHit();

private:
    void updateVisual();
    void updateSelectionVisual();
    void scaleSpriteToVisualSize(cocos2d::Sprite* sprite, float scaleMultiplier = 1.0f);

    std::string textureForCell(const match3::Cell& cell) const;
    std::string textureForSpecial(match3::SpecialType special) const;

private:
    match3::Cell cell_;
    cocos2d::Sprite* baseSprite_ = nullptr;
    cocos2d::Sprite* specialSprite_ = nullptr;
    cocos2d::DrawNode* selectionNode_ = nullptr;

    bool selected_ = false;
    float visualSize_ = 56.0f;
};
