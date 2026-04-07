#include "Input.h"

#include <conio.h>

namespace {
InputAction DecodeKey(int key) {
    if (key == 224 || key == 0) {
        const int arrow = _getch();
        switch (arrow) {
        case 72:
            return InputAction::MoveUp;
        case 80:
            return InputAction::MoveDown;
        case 75:
            return InputAction::MoveLeft;
        case 77:
            return InputAction::MoveRight;
        default:
            return InputAction::None;
        }
    }

    switch (key) {
    case 'a':
    case 'A':
        return InputAction::MoveLeft;
    case 'd':
    case 'D':
        return InputAction::MoveRight;
    case 'w':
    case 'W':
        return InputAction::MoveUp;
    case 's':
    case 'S':
        return InputAction::MoveDown;
    case 'p':
    case 'P':
        return InputAction::PauseToggle;
    case 'k':
    case 'K':
        return InputAction::Save;
    case 'l':
    case 'L':
        return InputAction::Load;
    case 'q':
    case 'Q':
    case 'x':
    case 'X':
        return InputAction::Quit;
    case 13:
        return InputAction::Start;
    default:
        return InputAction::None;
    }
}
} // namespace

std::vector<InputAction> Input::PollActions() const {
    std::vector<InputAction> actions;
    while (_kbhit()) {
        const InputAction action = DecodeKey(_getch());
        if (action != InputAction::None) {
            actions.push_back(action);
        }
    }
    return actions;
}
