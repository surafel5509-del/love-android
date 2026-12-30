// LOVE3D — heightfield terrain.
//
// A regular-grid terrain generated from layered value noise. Produces a
// MeshData (positions, normals, uvs, indices) ready for the renderer, plus
// height/normal sampling queries used by physics, water and the editor.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/MeshData.h"

#include <memory>
#include <vector>

namespace love3d
{

struct TerrainSettings
{
    int width = 64;          // grid resolution (vertices per side)
    float size = 100.0f;     // world-space size of one side
    float maxHeight = 10.0f; // peak amplitude
    float baseHeight = 0.0f; // base elevation
    int octaves = 4;         // noise octaves
    float persistence = 0.5f;
    float lacunarity = 2.0f;
    float scale = 0.05f;     // noise spatial frequency
};

class Terrain
{
public:
    Terrain();

    void setSettings(const TerrainSettings &s);
    const TerrainSettings &getSettings() const { return settings_; }

    // Generate (or regenerate) the heightfield and build the mesh.
    void generate();
    bool isGenerated() const { return generated_; }

    // Height at world (x, z). Linear interpolation between grid samples.
    float heightAt(float x, float z) const;

    // Surface normal at world (x, z) (finite differences).
    Vec3 normalAt(float x, float z) const;

    // Grid dimensions / world size.
    int getWidth() const { return settings_.width; }
    float getSize() const { return settings_.size; }
    const std::vector<float> &getHeights() const { return heights_; }

    // The generated mesh (positions/normals/uvs/indices). Valid after generate().
    std::shared_ptr<MeshData> getMesh() const { return mesh_; }

private:
    TerrainSettings settings_;
    std::vector<float> heights_; // width*width heightfield
    std::shared_ptr<MeshData> mesh_;
    bool generated_ = false;

    // Value noise (deterministic, seeded).
    float noise(float x, float y) const;
    float fbm(float x, float y) const;
};

} // namespace love3d
