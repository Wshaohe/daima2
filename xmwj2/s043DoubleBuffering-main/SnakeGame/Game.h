#pragma once

#include "Food.h"
#include "Input.h"
#include "Renderer.h"
#include "SaveSystem.h"
#include "Snake.h"

#include <chrono>
#include <random>
#include <string>

class Game {
public:
    Game();
    bool Initialize();
    void Run();

private:
    void Reset();
    void HandleInput();
    void Update();
    void Render();
    void UpdateDifficultyFromScore();

    void HandleWallWrap();
    bool IsDirectionAction(InputAction action) const;
    Direction ToDirection(InputAction action) const;
    bool IsOppositeDirection(Direction a, Direction b) const;

    int width_{30};
    int height_{30};
    int score_{0};
    int difficultyLevel_{1};
    int moveIntervalMs_{220};
    std::chrono::milliseconds moveAccumulator_{0};
    Direction pendingDirection_{Direction::Stop};
    bool hasPendingDirection_{false};

    GameState state_{GameState::Start};
    Snake snake_;
    Food food_;
    Renderer renderer_;
    Input input_;
    SaveSystem saveSystem_;

    std::mt19937 rng_;
    std::string statusText_;
    std::string saveFilePath_{"snake_save.txt"};

    static constexpr int kFrameMs = 16;
    static constexpr int kBaseMoveMs = 220;
    static constexpr int kSpeedupPerLevelMs = 15;
    static constexpr int kMinMoveMs = 90;
};
