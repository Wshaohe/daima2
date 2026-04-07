#include "Game.h"

#include <algorithm>
#include <chrono>
#include <sstream>
#include <thread>
#include <windows.h>

Game::Game()
    : renderer_(width_, height_),
      rng_(static_cast<unsigned int>(std::chrono::steady_clock::now().time_since_epoch().count())) {}

bool Game::Initialize() {
    SetConsoleOutputCP(CP_UTF8);
    if (!renderer_.Initialize()) {
        return false;
    }
    Reset();
    state_ = GameState::Start;
    statusText_ = "按 Ｅｎｔｅｒ 开始，Ｐ 暂停，Ｋ 存档，Ｌ 读档，Ｑ 退出";
    return true;
}

void Game::Run() {
    auto previous = std::chrono::steady_clock::now();
    while (state_ != GameState::Exit) {
        const auto now = std::chrono::steady_clock::now();
        auto delta = std::chrono::duration_cast<std::chrono::milliseconds>(now - previous);
        previous = now;

        if (delta > std::chrono::milliseconds(200)) {
            delta = std::chrono::milliseconds(200);
        }

        if (state_ == GameState::Running) {
            moveAccumulator_ += delta;
        }

        HandleInput();

        while (state_ == GameState::Running &&
               moveAccumulator_ >= std::chrono::milliseconds(moveIntervalMs_)) {
            if (hasPendingDirection_) {
                snake_.SetDirection(pendingDirection_);
                hasPendingDirection_ = false;
            }
                Update();
            if (state_ == GameState::Running) {
                moveAccumulator_ -= std::chrono::milliseconds(moveIntervalMs_);
            }
        }

        Render();
        std::this_thread::sleep_for(std::chrono::milliseconds(kFrameMs));
    }
}

void Game::Reset() {
    snake_.Reset(width_ / 2, height_ / 2);
    food_.Spawn(width_, height_, snake_.GetBody(), rng_);
    score_ = 0;
    difficultyLevel_ = 1;
    moveIntervalMs_ = kBaseMoveMs;
    moveAccumulator_ = std::chrono::milliseconds(0);
    pendingDirection_ = Direction::Stop;
    hasPendingDirection_ = false;
}

void Game::HandleInput() {
    const auto actions = input_.PollActions();
    const Direction currentDirection = snake_.GetDirection();
    for (const InputAction action : actions) {
        if (action == InputAction::Quit) {
            state_ = GameState::Exit;
            return;
        }

        if (action == InputAction::Start) {
            if (state_ == GameState::Start || state_ == GameState::GameOver) {
                Reset();
                state_ = GameState::Running;
                statusText_ = "游戏进行中";
            }
            continue;
        }

        if (action == InputAction::PauseToggle) {
            if (state_ == GameState::Running) {
                state_ = GameState::Paused;
                statusText_ = "已暂停，按 Ｐ 继续";
            } else if (state_ == GameState::Paused) {
                state_ = GameState::Running;
                moveAccumulator_ = std::chrono::milliseconds(0);
                statusText_ = "继续游戏";
            }
            continue;
        }

        if (action == InputAction::Save) {
            SaveData data;
            data.snakeBody = snake_.GetBody();
            data.direction = snake_.GetDirection();
            data.food = food_.GetPosition();
            data.score = score_;
            data.state = state_;
            statusText_ = saveSystem_.Save(saveFilePath_, data) ? "存档成功: snake_save.txt" : "存档失败";
            continue;
        }

        if (action == InputAction::Load) {
            SaveData data;
            if (saveSystem_.Load(saveFilePath_, data) && !data.snakeBody.empty()) {
                snake_.Restore(data.snakeBody, data.direction);
                food_.SetPosition(data.food);
                score_ = data.score;
                UpdateDifficultyFromScore();
                state_ = (data.state == GameState::Paused) ? GameState::Paused : GameState::Running;
                moveAccumulator_ = std::chrono::milliseconds(0);
                pendingDirection_ = Direction::Stop;
                hasPendingDirection_ = false;
                statusText_ = "读档成功";
            } else {
                statusText_ = "读档失败：未找到或格式错误";
            }
            continue;
        }

        if (state_ == GameState::Running && IsDirectionAction(action)) {
            const Direction candidate = ToDirection(action);
            if (!IsOppositeDirection(candidate, currentDirection)) {
                pendingDirection_ = candidate;
                hasPendingDirection_ = true;
            }
        }
    }
}

void Game::Update() {
    snake_.Move();
    HandleWallWrap();

    if (snake_.SelfCollision()) {
        state_ = GameState::GameOver;
        statusText_ = "撞到自己，游戏结束。按 Enter 重新开始";
        return;
    }

    if (snake_.GetHead() == food_.GetPosition()) {
        score_ += 10;
        const int previousLevel = difficultyLevel_;
        UpdateDifficultyFromScore();
        snake_.Grow();
        food_.Spawn(width_, height_, snake_.GetBody(), rng_);
        if (difficultyLevel_ > previousLevel) {
            statusText_ = "难度提升：移动速度已提高";
        }
    }

}

void Game::Render() {
    renderer_.BeginFrame();
    renderer_.DrawBorder();
    renderer_.DrawSnake(snake_.GetBody());
    renderer_.DrawFood(food_.GetPosition());

    const int panelCol = width_ + 5;
    renderer_.DrawText(1, panelCol, "┌────────  游戏信息  ────────");

    std::ostringstream scoreText;
    scoreText << "分数：" << score_;
    renderer_.DrawText(3, panelCol, scoreText.str());

    std::ostringstream levelText;
    levelText << "难度：" << difficultyLevel_ << "级";
    renderer_.DrawText(4, panelCol, levelText.str());

    std::ostringstream speedText;
    speedText << "移速：" << moveIntervalMs_ << "ｍｓ／步";
    renderer_.DrawText(5, panelCol, speedText.str());

    renderer_.DrawText(7, panelCol, "操作：ＷＡＳＤ／方向键移动");
    renderer_.DrawText(8, panelCol, "Ｐ暂停  Ｋ存档  Ｌ读档  Ｑ退出");

    switch (state_) {
    case GameState::Start:
        renderer_.DrawText(10, panelCol, "状态：开始界面（按 Ｅｎｔｅｒ 开始）");
        break;
    case GameState::Running:
        renderer_.DrawText(10, panelCol, "状态：运行中");
        break;
    case GameState::Paused:
        renderer_.DrawText(10, panelCol, "状态：暂停");
        break;
    case GameState::GameOver:
        renderer_.DrawText(10, panelCol, "状态：结束");
        break;
    case GameState::Exit:
        renderer_.DrawText(10, panelCol, "状态：退出");
        break;
    }

    renderer_.DrawText(12, panelCol, "提示：");
    renderer_.DrawText(13, panelCol, statusText_);
    renderer_.Present();
}

void Game::UpdateDifficultyFromScore() {
    difficultyLevel_ = score_ / 50 + 1;
    const int speedup = (difficultyLevel_ - 1) * kSpeedupPerLevelMs;
    moveIntervalMs_ = std::max(kMinMoveMs, kBaseMoveMs - speedup);
}

void Game::HandleWallWrap() {
    Point& head = const_cast<Point&>(snake_.GetHead());
    if (head.x < 0) {
        head.x = width_ - 1;
    } else if (head.x >= width_) {
        head.x = 0;
    }
    if (head.y < 0) {
        head.y = height_ - 1;
    } else if (head.y >= height_) {
        head.y = 0;
    }
}

bool Game::IsDirectionAction(InputAction action) const {
    return action == InputAction::MoveLeft || action == InputAction::MoveRight ||
           action == InputAction::MoveUp || action == InputAction::MoveDown;
}

Direction Game::ToDirection(InputAction action) const {
    switch (action) {
    case InputAction::MoveLeft:
        return Direction::Left;
    case InputAction::MoveRight:
        return Direction::Right;
    case InputAction::MoveUp:
        return Direction::Up;
    case InputAction::MoveDown:
        return Direction::Down;
    default:
        return Direction::Stop;
    }
}

bool Game::IsOppositeDirection(Direction a, Direction b) const {
    return (a == Direction::Left && b == Direction::Right) ||
           (a == Direction::Right && b == Direction::Left) ||
           (a == Direction::Up && b == Direction::Down) ||
           (a == Direction::Down && b == Direction::Up);
}
