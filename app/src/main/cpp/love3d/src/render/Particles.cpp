// LOVE3D — particle system.
// Zlib license.
#include "love3d/render/Particles.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace love3d
{

ParticleSystem::ParticleSystem()
{
    particles_.reserve(maxParticles_);
}

void ParticleSystem::setMaxParticles(size_t n)
{
    maxParticles_ = n;
    particles_.reserve(n);
}

void ParticleSystem::addEmitter(const Emitter &e)
{
    emitters_.push_back(e);
}

void ParticleSystem::clearEmitters()
{
    emitters_.clear();
}

Vec3 ParticleSystem::randomDirection(const Vec3 &dir, float spread) const
{
    // Build an orthonormal basis around `dir`, then sample within a cone.
    Vec3 forward = dir.normalized();
    if (forward.lengthSquared() < 1e-6f)
        forward = Vec3(0, 1, 0);
    Vec3 up = (std::abs(forward.y) < 0.99f) ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
    Vec3 right = forward.cross(up).normalized();
    up = right.cross(forward).normalized();

    float theta = spread * (float)(std::rand() % 1000) / 1000.0f;
    float phi = (float)(std::rand() % 1000) / 1000.0f * TWO_PI;
    float sinT = std::sin(theta);
    Vec3 local(sinT * std::cos(phi), std::cos(theta), sinT * std::sin(phi));
    return right * local.x + up * local.y + forward * local.z;
}

size_t ParticleSystem::spawn(const Emitter &e)
{
    if (count_ >= maxParticles_)
        return count_;
    Particle p;
    p.position = e.position;
    p.velocity = randomDirection(e.direction, e.spread) * 2.0f;
    p.gravity = e.gravity;
    p.color = e.color;
    p.size = e.size;
    p.maxLife = e.lifetime;
    p.life = e.lifetime;
    p.alive = true;
    particles_.push_back(p);
    ++count_;
    return count_ - 1;
}

void ParticleSystem::update(float dt)
{
    for (Emitter &e : emitters_)
    {
        if (!e.emitting)
            continue;
        e.accumulator += e.rate * dt;
        while (e.accumulator >= 1.0f)
        {
            spawn(e);
            e.accumulator -= 1.0f;
        }
    }

    for (size_t i = 0; i < particles_.size(); ++i)
    {
        Particle &p = particles_[i];
        if (!p.alive)
            continue;
        p.velocity += p.gravity * dt;
        p.position += p.velocity * dt;
        p.life -= dt;
        if (p.life <= 0.0f)
        {
            p.alive = false;
        }
    }
}

void ParticleSystem::compact()
{
    std::vector<Particle> alive;
    alive.reserve(count_);
    for (const Particle &p : particles_)
        if (p.alive)
            alive.push_back(p);
    particles_ = std::move(alive);
    count_ = particles_.size();
}

size_t ParticleSystem::aliveCount() const
{
    size_t n = 0;
    for (const Particle &p : particles_)
        if (p.alive)
            ++n;
    return n;
}

} // namespace love3d
