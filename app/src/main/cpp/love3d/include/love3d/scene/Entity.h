// LOVE3D — entity handle.
// Zlib license.
#pragma once

#include <cstdint>

namespace love3d
{

// A stable entity handle. The `generation` guards against ABA problems when ids
// are recycled after an entity is destroyed.
struct Entity
{
    uint32_t id = 0;
    uint32_t generation = 0;

    Entity() = default;
    Entity(uint32_t id_, uint32_t gen_) : id(id_), generation(gen_) {}

    bool operator==(const Entity &o) const { return id == o.id && generation == o.generation; }
    bool operator!=(const Entity &o) const { return !(*this == o); }
    bool operator<(const Entity &o) const { return id < o.id; }

    // Invalid/null entity.
    static Entity null() { return Entity(0, 0); }
    bool isNull() const { return id == 0 && generation == 0; }
};

} // namespace love3d
