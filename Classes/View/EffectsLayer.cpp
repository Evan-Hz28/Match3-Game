#include "View/EffectsLayer.h"

USING_NS_CC;

bool EffectsLayer::init() {
    if (!Node::init()) {
        return false;
    }
    return true;
}

void EffectsLayer::playRocketRow(const Vec2& center) {
    playPulseAt(center, Color4F(1.0f, 0.85f, 0.15f, 0.75f));
}

void EffectsLayer::playRocketCol(const Vec2& center) {
    playPulseAt(center, Color4F(0.25f, 0.75f, 1.0f, 0.75f));
}

void EffectsLayer::playRectBomb(const Vec2& center) {
    playPulseAt(center, Color4F(1.0f, 0.22f, 0.12f, 0.72f));
}

void EffectsLayer::playCrossBomb(const Vec2& center) {
    playPulseAt(center, Color4F(0.72f, 0.36f, 1.0f, 0.72f));
}

void EffectsLayer::playLuggageCollect(const Vec2& from, const Vec2& to) {
    auto dot = DrawNode::create();
    dot->drawSolidCircle(Vec2::ZERO, 8.0f, 0.0f, 18, Color4F(1.0f, 0.92f, 0.24f, 0.9f));
    dot->setPosition(from);
    addChild(dot);
    dot->runAction(Sequence::create(
        MoveTo::create(0.22f, to),
        FadeOut::create(0.08f),
        RemoveSelf::create(),
        nullptr));
}

void EffectsLayer::playWinEffect() {
    auto label = Label::createWithSystemFont("Great", "Arial", 42);
    label->setTextColor(Color4B(255, 238, 92, 255));
    label->setPosition(Vec2(getContentSize().width * 0.5f, getContentSize().height * 0.56f));
    label->setScale(0.4f);
    addChild(label, 10);
    label->runAction(Sequence::create(
        EaseBackOut::create(ScaleTo::create(0.22f, 1.0f)),
        DelayTime::create(0.8f),
        FadeOut::create(0.25f),
        RemoveSelf::create(),
        nullptr));
}

void EffectsLayer::playPulseAt(const Vec2& center, const Color4F& color) {
    auto pulse = DrawNode::create();
    pulse->drawSolidCircle(Vec2::ZERO, 18.0f, 0.0f, 24, color);
    pulse->setPosition(center);
    addChild(pulse);
    pulse->runAction(Sequence::create(
        Spawn::create(
            ScaleTo::create(0.18f, 2.0f),
            FadeOut::create(0.18f),
            nullptr),
        RemoveSelf::create(),
        nullptr));
}
