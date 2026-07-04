#include "Core/Match3Game.h"

#include <unordered_set>

namespace match3 {

namespace {

GameEvent makeSimpleEvent(GameEventType type) {
    GameEvent event;
    event.type = type;
    return event;
}

GameEvent makeCellsEvent(GameEventType type, const std::vector<GridPos>& cells) {
    GameEvent event;
    event.type = type;
    event.cells = cells;
    return event;
}

GameEvent makeCellsEvent(GameEventType type, const CellSet& cells) {
    GameEvent event;
    event.type = type;
    event.cells.assign(cells.begin(), cells.end());
    return event;
}

Cell makeSpecialCell(SpecialType special) {
    Cell cell;
    cell.kind = CellKind::Normal;
    cell.color = CellColor::None;
    cell.special = special;
    return cell;
}

bool canBeCleared(const Cell& cell) {
    return cell.isNormal() || cell.isLuggage();
}

} // namespace

Match3Game::Match3Game(const LevelConfig& config)
    : config_(config),
      board_(BoardInitializer().createBoard(config)),
      goalTracker_(config.luggageTarget) {
}

const Board& Match3Game::board() const {
    return board_;
}

GameState Match3Game::state() const {
    return state_;
}

int Match3Game::remainingLuggage() const {
    return goalTracker_.remaining();
}

std::vector<GameEvent> Match3Game::trySwap(GridPos a, GridPos b) {
    if (state_ == GameState::Finished || !isSwapAllowed(a, b)) {
        GameEvent invalid = makeSimpleEvent(GameEventType::InvalidSwap);
        invalid.from = a;
        invalid.to = b;
        return {invalid};
    }

    state_ = GameState::Swapping;

    bool bothSpecial = hasSpecialAt(a) && hasSpecialAt(b);
    bool anySpecial = hasSpecialAt(a) || hasSpecialAt(b);
    if (bothSpecial && comboResolver_.canCombo(board_.cellAt(a).special, board_.cellAt(b).special)) {
        return resolveCombo(a, b);
    }

    board_.swapCells(a, b);

    GameEvent swap = makeSimpleEvent(GameEventType::Swap);
    swap.from = a;
    swap.to = b;

    if (anySpecial) {
        std::vector<GameEvent> events{swap};
        GridPos triggerPos = hasSpecialAt(a) ? a : b;
        std::vector<GameEvent> specialEvents = resolveSingleSpecial(triggerPos);
        events.insert(events.end(), specialEvents.begin(), specialEvents.end());
        appendWinIfNeeded(events);
        state_ = goalTracker_.isComplete() ? GameState::Finished : GameState::Idle;
        return events;
    }

    if (matchFinder_.findMatches(board_).empty()) {
        board_.swapCells(a, b);
        state_ = GameState::Idle;

        GameEvent invalid = makeSimpleEvent(GameEventType::InvalidSwap);
        invalid.from = a;
        invalid.to = b;
        return {invalid};
    }

    std::vector<GameEvent> events{swap};
    std::vector<GameEvent> resolved = resolveAfterValidSwap(a, b);
    events.insert(events.end(), resolved.begin(), resolved.end());
    appendWinIfNeeded(events);
    state_ = goalTracker_.isComplete() ? GameState::Finished : GameState::Idle;
    return events;
}

bool Match3Game::isSwapAllowed(GridPos a, GridPos b) const {
    return state_ == GameState::Idle
        && board_.areAdjacent(a, b)
        && !board_.cellAt(a).isLuggage()
        && !board_.cellAt(b).isLuggage()
        && !board_.cellAt(a).isEmpty()
        && !board_.cellAt(b).isEmpty();
}

bool Match3Game::hasSpecialAt(GridPos pos) const {
    return board_.isInside(pos) && board_.cellAt(pos).hasSpecial();
}

std::vector<GameEvent> Match3Game::resolveAfterValidSwap(GridPos a, GridPos b) {
    (void)a;
    (void)b;
    return resolveMatchesLoop();
}

std::vector<GameEvent> Match3Game::resolveMatchesLoop() {
    std::vector<GameEvent> events;
    state_ = GameState::Matching;

    while (true) {
        std::vector<MatchGroup> matches = matchFinder_.findMatches(board_);
        if (matches.empty()) {
            break;
        }

        state_ = GameState::Resolving;

        CellSet clearSet;
        std::vector<MatchGroup> syntheses;
        for (const MatchGroup& match : matches) {
            for (GridPos pos : match.cells) {
                if (board_.isInside(pos) && board_.cellAt(pos).isNormal()) {
                    clearSet.insert(pos);
                }
            }
            if (match.synthesize != SpecialType::None && board_.isInside(match.pivot)) {
                syntheses.push_back(match);
                clearSet.erase(match.pivot);
            }
        }

        std::vector<GameEvent> clearEvents = resolveClearCells(clearSet);
        events.insert(events.end(), clearEvents.begin(), clearEvents.end());

        for (const MatchGroup& match : syntheses) {
            board_.setCell(match.pivot, makeSpecialCell(match.synthesize));

            GameEvent event = makeSimpleEvent(GameEventType::CreateSpecial);
            event.cells.push_back(match.pivot);
            event.special = match.synthesize;
            events.push_back(event);
        }

        state_ = GameState::Dropping;
        GravityResult gravity = gravityResolver_.apply(board_, config_.board.colorCount);
        appendGravityEvents(events, gravity);
    }

    return events;
}

std::vector<GameEvent> Match3Game::resolveClearCells(const CellSet& cells) {
    std::vector<GameEvent> events;
    if (cells.empty()) {
        return events;
    }

    CellSet actualClears;
    for (GridPos pos : cells) {
        if (board_.isInside(pos) && canBeCleared(board_.cellAt(pos))) {
            actualClears.insert(pos);
        }
    }

    std::vector<GridPos> directLuggage = goalTracker_.collectDirectLuggage(board_, actualClears);
    for (GridPos pos : actualClears) {
        if (board_.isInside(pos) && board_.cellAt(pos).isNormal()) {
            board_.clearCell(pos);
        }
    }
    std::vector<GridPos> hitLuggage = goalTracker_.collectHitLuggage(board_, actualClears);

    events.push_back(makeCellsEvent(GameEventType::ClearCells, actualClears));

    std::vector<GridPos> allLuggageHits = directLuggage;
    allLuggageHits.insert(allLuggageHits.end(), hitLuggage.begin(), hitLuggage.end());
    if (!allLuggageHits.empty()) {
        events.push_back(makeCellsEvent(GameEventType::HitLuggage, allLuggageHits));
    }

    return events;
}

std::vector<GameEvent> Match3Game::resolveCombo(GridPos a, GridPos b) {
    std::vector<GameEvent> events;

    ComboResult combo = comboResolver_.resolve(board_, a, b);
    board_.swapCells(a, b);

    GameEvent swap = makeSimpleEvent(GameEventType::Swap);
    swap.from = a;
    swap.to = b;
    events.push_back(swap);

    GameEvent comboEvent = makeCellsEvent(GameEventType::TriggerCombo, combo.firstClear);
    comboEvent.from = a;
    comboEvent.to = b;
    events.push_back(comboEvent);

    std::vector<GameEvent> firstClear = resolveClearCells(combo.firstClear);
    events.insert(events.end(), firstClear.begin(), firstClear.end());

    GravityResult gravity = gravityResolver_.apply(board_, config_.board.colorCount);
    appendGravityEvents(events, gravity);

    if (combo.requiresGravityBeforeSecond) {
        GridPos center = chooseSecondCrossCenter();
        CellSet secondClear;
        for (int col = 0; col < board_.cols(); ++col) {
            secondClear.insert(GridPos{center.row, col});
        }
        for (int row = 0; row < board_.rows(); ++row) {
            secondClear.insert(GridPos{row, center.col});
        }

        GameEvent second = makeCellsEvent(GameEventType::TriggerSpecial, secondClear);
        second.from = center;
        second.to = center;
        second.special = SpecialType::CrossBomb;
        events.push_back(second);

        std::vector<GameEvent> secondClearEvents = resolveClearCells(secondClear);
        events.insert(events.end(), secondClearEvents.begin(), secondClearEvents.end());

        GravityResult secondGravity = gravityResolver_.apply(board_, config_.board.colorCount);
        appendGravityEvents(events, secondGravity);
    }

    std::vector<GameEvent> chainEvents = resolveMatchesLoop();
    events.insert(events.end(), chainEvents.begin(), chainEvents.end());
    appendWinIfNeeded(events);

    state_ = goalTracker_.isComplete() ? GameState::Finished : GameState::Idle;
    return events;
}

std::vector<GameEvent> Match3Game::resolveSingleSpecial(GridPos triggerPos) {
    std::vector<GameEvent> events;
    CellSet clearSet = specialResolver_.resolve(board_, triggerPos);

    GameEvent trigger = makeCellsEvent(GameEventType::TriggerSpecial, clearSet);
    trigger.from = triggerPos;
    trigger.to = triggerPos;
    trigger.special = board_.cellAt(triggerPos).special;
    events.push_back(trigger);

    std::vector<GameEvent> clearEvents = resolveClearCells(clearSet);
    events.insert(events.end(), clearEvents.begin(), clearEvents.end());

    GravityResult gravity = gravityResolver_.apply(board_, config_.board.colorCount);
    appendGravityEvents(events, gravity);

    std::vector<GameEvent> chainEvents = resolveMatchesLoop();
    events.insert(events.end(), chainEvents.begin(), chainEvents.end());
    return events;
}

GridPos Match3Game::chooseSecondCrossCenter() const {
    for (int row = 0; row < board_.rows(); ++row) {
        for (int col = 0; col < board_.cols(); ++col) {
            GridPos pos{row, col};
            if (board_.cellAt(pos).isNormal()) {
                return pos;
            }
        }
    }
    return GridPos{board_.rows() / 2, board_.cols() / 2};
}

void Match3Game::appendGravityEvents(std::vector<GameEvent>& events, const GravityResult& gravity) {
    if (!gravity.drops.empty()) {
        GameEvent drop = makeSimpleEvent(GameEventType::DropCells);
        for (const DropMove& move : gravity.drops) {
            drop.cells.push_back(move.to);
        }
        events.push_back(drop);
    }

    if (!gravity.fills.empty()) {
        GameEvent fill = makeSimpleEvent(GameEventType::FillCells);
        for (const FillCell& cell : gravity.fills) {
            fill.cells.push_back(cell.pos);
        }
        events.push_back(fill);
    }
}

void Match3Game::appendWinIfNeeded(std::vector<GameEvent>& events) {
    if (goalTracker_.isComplete()) {
        events.push_back(makeSimpleEvent(GameEventType::Win));
    }
}

} // namespace match3
