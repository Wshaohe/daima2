#include "Renderer.h"

#include <algorithm>

namespace {
std::wstring Utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return L"";
    }

    const int required = MultiByteToWideChar(
        CP_UTF8,
        0,
        text.c_str(),
        static_cast<int>(text.size()),
        nullptr,
        0);
    if (required <= 0) {
        return L"";
    }

    std::wstring result(static_cast<std::size_t>(required), L' ');
    MultiByteToWideChar(
        CP_UTF8,
        0,
        text.c_str(),
        static_cast<int>(text.size()),
        result.data(),
        required);
    return result;
}
} // namespace

Renderer::Renderer(int boardWidth, int boardHeight)
    : boardWidth_(boardWidth),
      boardHeight_(boardHeight),
            renderWidth_(std::max(100, boardWidth + 44)),
      renderHeight_(boardHeight + 8),
    screen_(renderHeight_, std::wstring(renderWidth_, L' ')),
    colors_(renderHeight_, std::vector<WORD>(renderWidth_, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE)) {}

Renderer::~Renderer() {
    if (bufferA_ != INVALID_HANDLE_VALUE) {
        CloseHandle(bufferA_);
    }
    if (bufferB_ != INVALID_HANDLE_VALUE) {
        CloseHandle(bufferB_);
    }
}

bool Renderer::Initialize() {
    bufferA_ = CreateConsoleScreenBuffer(
        GENERIC_WRITE,
        FILE_SHARE_WRITE,
        nullptr,
        CONSOLE_TEXTMODE_BUFFER,
        nullptr);

    bufferB_ = CreateConsoleScreenBuffer(
        GENERIC_WRITE,
        FILE_SHARE_WRITE,
        nullptr,
        CONSOLE_TEXTMODE_BUFFER,
        nullptr);

    if (bufferA_ == INVALID_HANDLE_VALUE || bufferB_ == INVALID_HANDLE_VALUE) {
        return false;
    }

    const auto configureBuffer = [this](HANDLE h) {
        COORD size{static_cast<SHORT>(renderWidth_), static_cast<SHORT>(renderHeight_)};
        SMALL_RECT rect{0, 0, static_cast<SHORT>(renderWidth_ - 1), static_cast<SHORT>(renderHeight_ - 1)};
        SetConsoleScreenBufferSize(h, size);
        SetConsoleWindowInfo(h, TRUE, &rect);
    };

    configureBuffer(bufferA_);
    configureBuffer(bufferB_);

    const HANDLE inputHandle = GetStdHandle(STD_INPUT_HANDLE);
    if (inputHandle != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(inputHandle, &mode)) {
            mode |= ENABLE_EXTENDED_FLAGS;
            mode &= ~ENABLE_QUICK_EDIT_MODE;
            mode &= ~ENABLE_MOUSE_INPUT;
            SetConsoleMode(inputHandle, mode);
        }
    }

    HideCursor(bufferA_);
    HideCursor(bufferB_);
    SetConsoleActiveScreenBuffer(bufferA_);
    return true;
}

void Renderer::BeginFrame() {
    for (auto& line : screen_) {
        line.assign(renderWidth_, L' ');
    }
    for (auto& lineColors : colors_) {
        lineColors.assign(renderWidth_, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    }
}

void Renderer::DrawBorder() {
    const int top = 0;
    const int bottom = boardHeight_ + 1;

    for (int x = 0; x < boardWidth_ + 2; ++x) {
        screen_[top][x] = L'＃';
        screen_[bottom][x] = L'＃';
        colors_[top][x] = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        colors_[bottom][x] = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    }

    for (int y = 1; y <= boardHeight_; ++y) {
        screen_[y][0] = L'＃';
        screen_[y][boardWidth_ + 1] = L'＃';
        colors_[y][0] = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
        colors_[y][boardWidth_ + 1] = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    }

    for (int y = 1; y <= boardHeight_; ++y) {
        for (int x = 1; x <= boardWidth_; ++x) {
            screen_[y][x] = L'　';
        }
    }
}

void Renderer::DrawSnake(const std::vector<Point>& body) {
    if (body.empty()) {
        return;
    }

    const Point& head = body.front();
    if (head.y >= 0 && head.y < boardHeight_ && head.x >= 0 && head.x < boardWidth_) {
        screen_[head.y + 1][head.x + 1] = L'Ｏ';
        colors_[head.y + 1][head.x + 1] = FOREGROUND_GREEN | FOREGROUND_INTENSITY;
    }

    for (std::size_t i = 1; i < body.size(); ++i) {
        const Point& p = body[i];
        if (p.y >= 0 && p.y < boardHeight_ && p.x >= 0 && p.x < boardWidth_) {
            screen_[p.y + 1][p.x + 1] = L'ｏ';
        }
    }
}

void Renderer::DrawFood(const Point& food) {
    if (food.y >= 0 && food.y < boardHeight_ && food.x >= 0 && food.x < boardWidth_) {
        screen_[food.y + 1][food.x + 1] = L'Ｆ';
        colors_[food.y + 1][food.x + 1] = FOREGROUND_RED | FOREGROUND_INTENSITY;
    }
}

void Renderer::DrawText(int row, int col, const std::string& text) {
    if (row < 0 || row >= renderHeight_ || col < 0 || col >= renderWidth_) {
        return;
    }
    const std::wstring wideText = Utf8ToWide(text);
    const int count = std::min(static_cast<int>(wideText.size()), renderWidth_ - col);
    for (int i = 0; i < count; ++i) {
        screen_[row][col + i] = wideText[i];
    }
}

void Renderer::DrawText(int row, const std::string& text) {
    DrawText(row, 0, text);
}

void Renderer::Present() {
    HANDLE backBuffer = useBufferA_ ? bufferB_ : bufferA_;
    std::vector<CHAR_INFO> frame(static_cast<std::size_t>(renderWidth_ * renderHeight_));
    for (int row = 0; row < renderHeight_; ++row) {
        for (int col = 0; col < renderWidth_; ++col) {
            CHAR_INFO& cell = frame[static_cast<std::size_t>(row * renderWidth_ + col)];
            cell.Char.UnicodeChar = screen_[row][col];
            cell.Attributes = colors_[row][col];
        }
    }

    COORD bufferSize{static_cast<SHORT>(renderWidth_), static_cast<SHORT>(renderHeight_)};
    COORD bufferCoord{0, 0};
    SMALL_RECT writeRegion{0, 0, static_cast<SHORT>(renderWidth_ - 1), static_cast<SHORT>(renderHeight_ - 1)};
    WriteConsoleOutputW(backBuffer, frame.data(), bufferSize, bufferCoord, &writeRegion);

    SetConsoleActiveScreenBuffer(backBuffer);
    useBufferA_ = !useBufferA_;
}

void Renderer::HideCursor(HANDLE h) const {
    CONSOLE_CURSOR_INFO cci{};
    cci.bVisible = FALSE;
    cci.dwSize = 1;
    SetConsoleCursorInfo(h, &cci);
}
