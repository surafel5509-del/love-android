// LOVE3D — AI / NPC systems.
//
// A lightweight NPC framework: a behavior state machine with transitions, a
// simple steering agent that navigates toward targets while avoiding a single
// avoidance point, and a waypoint-following behavior. The navigation is CPU
// only and testable; the Android backend can plug in a proper navmesh.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <functional>
#include <string>
#include <vector>

namespace love3d
{

enum class AIState
{
    IDLE,
    PATROL,
    CHASE,
    FLEE,
};

// A behavior state machine. Each state has an update callback; transitions
// are triggered by user code (or by built-in conditions like reaching a
// target). The machine owns a small per-agent context map.
class AIStateMachine
{
public:
    AIStateMachine();

    void setState(AIState s);
    AIState getState() const { return state_; }

    // Register an update callback for a state. Returns false if already set.
    bool setUpdate(AIState s, std::function<void(float)> fn);

    // Advance the current state. `dt` is the frame time.
    void update(float dt);

    // Context storage for passing data between states (targets, timers...).
    void setContext(const std::string &key, float value);
    float getContext(const std::string &key, float fallback = 0.0f) const;

private:
    AIState state_ = AIState::IDLE;
    std::function<void(float)> updateFns_[4];
    std::vector<std::pair<std::string, float>> context_;
};

// A steering agent that moves toward a target, with optional avoidance.
struct AIAgent
{
    Vec3 position{0, 0, 0};
    Vec3 velocity{0, 0, 0};
    Vec3 target{1, 0, 0};
    Vec3 avoidPoint{0, 0, 0};
    bool avoidanceActive = false;

    float maxSpeed = 5.0f;
    float maxForce = 10.0f;
    float arrivalRadius = 0.5f;

    // Compute the desired steering acceleration toward the target, steering
    // around `avoidPoint` when avoidanceActive.
    Vec3 steer(float dt);

    // Advance position by the steering result.
    void update(float dt);

    // Distance to the current target.
    float distanceToTarget() const { return position.distance(target); }
    bool atTarget() const { return distanceToTarget() <= arrivalRadius; }
};

// Waypoint patrol: cycles through a list of points.
struct Patrol
{
    std::vector<Vec3> points;
    size_t current = 0;
    AIAgent agent;

    void addPoint(const Vec3 &p) { points.push_back(p); }
    const Vec3 &getCurrentTarget() const;
    void advance();
};

} // namespace love3d
