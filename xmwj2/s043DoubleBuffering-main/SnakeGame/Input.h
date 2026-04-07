#pragma once

#include "Common.h"

#include <vector>

enum class InputAction {
    None = 0,
    MoveLeft,
    MoveRight,
    MoveUp,
    MoveDown,
    Start,
    PauseToggle,
    Save,
    Load,
    Quit
};

class Input {
public:
    std::vector<InputAction> PollActions() const;
};
