// LOVE3D — AI / NPC.
// Zlib license.
#include "love3d/ai/AI.h"

#include <algorithm>
#include <cmath>

namespace love3d
{

AIStateMachine::AIStateMachine()
{
    for (auto &fn : updateFns_)
        fn = nullptr;
}

void AIStateMachine::setState(AIState s) { state_ = s; }

bool AIStateMachine::setUpdate(AIState s, std::function<void(float)> fn)
{
    int i = (int)s;
    if (i < 0 || i >= 4)
        return false;
    if (updateFns_[i])
        return false;
    updateFns_[i] = std::move(fn);
    return true;
}

void AIStateMachine::update(float dt)
{
    int i = (int)state_;
    if (i >= 0 && i < 4 && updateFns_[i])
        updateFns_[i](dt);
}

void AIStateMachine::setContext(const std::string &key, float value)
{
    for (auto &kv : context_)
    {
        if (kv.first == key)
        {
            kv.second = value;
            return;
        }
    }
    context_.emplace_back(key, value);
}

float AIStateMachine::getContext(const std::string &key, float fallback) const
{
    for (const auto &kv : context_)
        if (kv.first == key)
            return kv.second;
    return fallback;
}

Vec3 AIAgent::steer(float dt)
{
    Vec3 desired = target - position;
    float dist = desired.length();
    if (dist < arrivalRadius)
        return Vec3(0, 0, 0);

    desired = desired.normalized() * maxSpeed;

    // Avoidance: steer away from the avoid point if it's in front.
    Vec3 avoid = Vec3(0, 0, 0);
    if (avoidanceActive)
    {
        Vec3 toAvoid = position - avoidPoint;
        float avoidDist = toAvoid.length();
        if (avoidDist < 2.0f && avoidDist > 1e-4f)
        {
            avoid = toAvoid.normalized() * maxSpeed * 2.0f;
        }
    }

    Vec3 steering = (desired + avoid - velocity).normalized() * maxForce;
    // Clamp force magnitude.
    float flen = steering.length();
    if (flen > maxForce)
        steering = steering.normalized() * maxForce;

    (void)dt;
    return steering;
}

void AIAgent::update(float dt)
{
    Vec3 accel = steer(dt);
    velocity += accel * dt;
    // Clamp speed.
    float speed = velocity.length();
    if (speed > maxSpeed)
        velocity = velocity.normalized() * maxSpeed;
    position += velocity * dt;
}

const Vec3 &Patrol::getCurrentTarget() const
{
    if (points.empty())
        return agent.position;
    return points[current];
}

void Patrol::advance()
{
    if (points.empty())
        return;
    current = (current + 1) % points.size();
    agent.target = points[current];
}

} // namespace love3d
