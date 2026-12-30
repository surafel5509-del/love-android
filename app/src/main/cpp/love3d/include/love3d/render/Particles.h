// LOVE3D — GPU-friendly CPU particle system.
//
// Particles are stored in a flat SoA array for cache-friendly updates and can
// be reinterpreted as a vertex buffer by the GLES backend. Emission, forces,
// lifetime and size-over-life are supported.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <cstdint>
#include <vector>

namespace love3d
{

struct Particle
{
    Vec3 position;
    Vec3 velocity;
    Vec3 gravity;   // per-particle gravity accel
    Vec4 color;     // RGBA
    float size;
    float life;     // remaining
    float maxLife;
    bool alive = false;
};

struct Emitter
{
    Vec3 position{0, 0, 0};
    Vec3 direction{0, 1, 0};     // primary emission direction
    float spread = 0.2f;         // angular spread (radians)
    float rate = 10.0f;          // particles per second
    float lifetime = 1.0f;       // base lifetime (seconds)
    float size = 0.1f;           // base size
    Vec4 color{1, 1, 1, 1};
    Vec3 gravity{0, -9.81f, 0};
    bool emitting = true;

    // Accumulated emission accumulator (fractional particles).
    float accumulator = 0.0f;
};

class ParticleSystem
{
public:
    ParticleSystem();

    void setMaxParticles(size_t n);
    size_t getMaxParticles() const { return maxParticles_; }
    size_t getParticleCount() const { return count_; }
    const std::vector<Particle> &getParticles() const { return particles_; }

    void addEmitter(const Emitter &e);
    Emitter &getEmitter(size_t i) { return emitters_[i]; }
    size_t getEmitterCount() const { return emitters_.size(); }
    void clearEmitters();

    // Spawn a single particle (used by tests and burst effects).
    size_t spawn(const Emitter &e);

    // Advance the simulation by dt seconds.
    void update(float dt);

    // Remove all dead particles, compacting the array.
    void compact();

    // Total alive particles across all emitters.
    size_t aliveCount() const;

private:
    size_t maxParticles_ = 1024;
    std::vector<Particle> particles_;
    std::vector<Emitter> emitters_;
    size_t count_ = 0; // number of active slots (particles_.size())

    Vec3 randomDirection(const Vec3 &dir, float spread) const;
};

} // namespace love3d
