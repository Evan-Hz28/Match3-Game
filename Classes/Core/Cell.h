#pragma once

#include "Match3Types.h"

namespace match3 {

struct Cell {
    CellKind kind = CellKind::Empty;
    CellColor color = CellColor::None;
    SpecialType special = SpecialType::None;

    bool isEmpty() const {
        return kind == CellKind::Empty;
    }

    bool isNormal() const {
        return kind == CellKind::Normal;
    }

    bool isLuggage() const {
        return kind == CellKind::Luggage;
    }

    bool hasSpecial() const {
        return special != SpecialType::None;
    }
};

} // namespace match3
