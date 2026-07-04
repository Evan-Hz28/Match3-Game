#pragma once

#include <vector>
#include "Board.h"
#include "BoardInitializer.h"
#include "ComboResolver.h"
#include "GameEvent.h"
#include "GoalTracker.h"
#include "GravityResolver.h"
#include "MatchFinder.h"
#include "SpecialResolver.h"

namespace match3 {

class Match3Game {
public:
    explicit Match3Game(const LevelConfig& config);

    const Board& board() const;
    GameState state() const;
    int remainingLuggage() const;

    std::vector<GameEvent> trySwap(GridPos a, GridPos b);

private:
    bool isSwapAllowed(GridPos a, GridPos b) const;
    bool hasSpecialAt(GridPos pos) const;

    std::vector<GameEvent> resolveAfterValidSwap(GridPos a, GridPos b);
    std::vector<GameEvent> resolveMatchesLoop();
    std::vector<GameEvent> resolveClearCells(const CellSet& cells);
    std::vector<GameEvent> resolveCombo(GridPos a, GridPos b);
    std::vector<GameEvent> resolveSingleSpecial(GridPos triggerPos);

    GridPos chooseSecondCrossCenter() const;
    void appendGravityEvents(std::vector<GameEvent>& events, const GravityResult& gravity);
    void appendWinIfNeeded(std::vector<GameEvent>& events);

private:
    LevelConfig config_;
    Board board_;
    GameState state_ = GameState::Idle;

    MatchFinder matchFinder_;
    GravityResolver gravityResolver_;
    SpecialResolver specialResolver_;
    ComboResolver comboResolver_;
    GoalTracker goalTracker_;
};

} // namespace match3
