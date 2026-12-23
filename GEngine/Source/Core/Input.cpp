#include "PCH.hpp"

#include "Input.hpp"

namespace GEngine {

namespace {

[[nodiscard]] bool IsWindowFocused() {
    const HWND activeWindow{::GetActiveWindow()};
    return activeWindow != nullptr && activeWindow == ::GetForegroundWindow();
}

} // namespace

bool Input::IsKeyDown(int vkCode) {
    return IsWindowFocused() && (::GetAsyncKeyState(vkCode) & 0x8000) != 0;
}

POINT Input::GetCursorPosition() {
    POINT pos;
    ::GetCursorPos(&pos);
    return pos;
}

void Input::SetCursorPosition(int x, int y) {
    ::SetCursorPos(x, y);
}

void Input::ShowCursor(bool show) {
    ::ShowCursor(show ? TRUE : FALSE);
}

void Input::HideCursor() {
    ShowCursor(false);
}

} // namespace GEngine
