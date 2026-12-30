// LOVE3D — input manager.
// Zlib license.
#include "love3d/input/Input.h"

namespace love3d
{

InputManager::InputManager() = default;

void InputManager::pressButton(Button b)
{
    int i = (int)b;
    if (i < 0 || i >= (int)Button::COUNT)
        return;
    state_.buttonHeld[i] = true;
    state_.buttonPressed[i] = true;
}

void InputManager::releaseButton(Button b)
{
    int i = (int)b;
    if (i < 0 || i >= (int)Button::COUNT)
        return;
    state_.buttonHeld[i] = false;
}

void InputManager::setAxis(InputAxis a, float value)
{
    int i = (int)a;
    if (i < 0 || i >= (int)InputAxis::COUNT)
        return;
    state_.axis[i] = value;
}

void InputManager::addTouch(const TouchPoint &t)
{
    // Replace if the id already exists.
    for (TouchPoint &p : state_.touches)
    {
        if (p.id == t.id)
        {
            p = t;
            return;
        }
    }
    state_.touches.push_back(t);
}

void InputManager::removeTouch(int id)
{
    for (auto it = state_.touches.begin(); it != state_.touches.end(); ++it)
    {
        if (it->id == id)
        {
            state_.touches.erase(it);
            return;
        }
    }
}

void InputManager::setPointer(float x, float y, bool down)
{
    state_.pointer = Vec2(x, y);
    state_.pointerDown = down;
}

void InputManager::endFrame()
{
    // "Pressed" is an edge: it stays true only for the frame it was raised.
    for (int i = 0; i < (int)Button::COUNT; ++i)
        state_.buttonPressed[i] = false;
}

Vec2 InputManager::touchToPointer(const TouchPoint &t) const
{
    return Vec2(t.position.x, t.position.y);
}

void InputManager::setState(const InputState &s) { state_ = s; }

} // namespace love3d
