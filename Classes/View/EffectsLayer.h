#pragma once

#include "cocos2d.h"
#include "Core/Match3Types.h"

class EffectsLayer : public cocos2d::Node {
public:
    CREATE_FUNC(EffectsLayer);

    bool init() override;

    void playRocketRow(const cocos2d::Vec2& center);
    void playRocketCol(const cocos2d::Vec2& center);
    void playRectBomb(const cocos2d::Vec2& center);
    void playCrossBomb(const cocos2d::Vec2& center);
    void playLuggageCollect(const cocos2d::Vec2& from, const cocos2d::Vec2& to);
    void playWinEffect();

private:
    void playPulseAt(const cocos2d::Vec2& center, const cocos2d::Color4F& color);
};
