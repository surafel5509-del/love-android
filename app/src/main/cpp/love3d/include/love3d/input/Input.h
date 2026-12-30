// LOVE3D — input management.
//
// A unified input abstraction over touch, gamepad and keyboard. The Android
// JNI layer pushes events into the InputManager; game logic reads axes,
// buttons and touch points through a stable API. Designed to be testable
// on the host by injecting synthetic events.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace love3d
{

enum class Button
{
    DPAD_UP,
    DPAD_DOWN,
    DPAD_LEFT,
    DPAD_RIGHT,
    A,
    B,
    X,
    Y,
    LB,
    RB,
    START,
    BACK,
    TOUCH,
    COUNT
};

enum class InputAxis
{
    LEFT_X,
    LEFT_Y,
    RIGHT_X,
    RIGHT_Y,
    TRIGGER_LEFT,
    TRIGGER_RIGHT,
    COUNT
};

struct TouchPoint
{
    int id = -1;
    Vec3 position; // in a normalized device-ish space (x, y in [-1,1], z = pressure)
};

struct InputState
{
    // Buttons: true = pressed this frame, held = current state.
    bool buttonPressed[(int)Button::COUNT] = {false};
    bool buttonHeld[(int)Button::COUNT] = {false};

    // Analog axes in [-1, 1] (triggers in [0, 1]).
    float axis[(int)InputAxis::COUNT] = {0, 0, 0, 0, 0, 0};

    // Multi-touch.
    std::vector<TouchPoint> touches;

    // Mouse / pointer in normalized device coordinates.
    Vec2 pointer{0, 0};
    bool pointerDown = false;
};

class InputManager
{
public:
    InputManager();

    // ---- Event injection (called by the platform layer) -------------------
    void pressButton(Button b);
    void releaseButton(Button b);
    void setAxis(InputAxis a, float value);
    void addTouch(const TouchPoint &t);
    void removeTouch(int id);
    void setPointer(float x, float y, bool down);

    // Clear per-frame "pressed" edges (call at end of each frame).
    void endFrame();

    // ---- Queries -----------------------------------------------------------
    const InputState &getState() const { return state_; }
    bool isButtonPressed(Button b) const { return state_.buttonPressed[(int)b]; }
    bool isButtonHeld(Button b) const { return state_.buttonHeld[(int)b]; }
    float getAxis(InputAxis a) const { return state_.axis[(int)a]; }

    // Map a touch point to a 2D screen position (x, y).
    Vec2 touchToPointer(const TouchPoint &t) const;

    // Inject a complete state (used by tests / replay).
    void setState(const InputState &s);

private:
    InputState state_;
};

} // namespace love3d
