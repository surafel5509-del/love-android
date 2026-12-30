// LOVE3D — terrain.
// Zlib license.
#include "love3d/terrain/Terrain.h"

#include <cmath>
#include <cstdint>

namespace love3d
{

namespace
{
// Deterministic integer hash for value noise.
inline uint32_t hash2(int x, int y, uint32_t seed)
{
    uint32_t h = seed + (uint32_t)(x * 374761393) + (uint32_t)(y * 668265263);
    h = (h ^ (h >> 13)) * 1274126177u;
    h = h ^ (h >> 16);
    return h;
}

// Smooth interpolation.
inline float smootherstep(float t)
{
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}
} // namespace

Terrain::Terrain() = default;

void Terrain::setSettings(const TerrainSettings &s)
{
    settings_ = s;
    generated_ = false;
    heights_.clear();
    mesh_.reset();
}

float Terrain::noise(float x, float y) const
{
    int xi = (int)std::floor(x);
    int yi = (int)std::floor(y);
    float xf = x - xi;
    float yf = y - yi;

    uint32_t h00 = hash2(xi, yi, 12345u);
    uint32_t h10 = hash2(xi + 1, yi, 12345u);
    uint32_t h01 = hash2(xi, yi + 1, 12345u);
    uint32_t h11 = hash2(xi + 1, yi + 1, 12345u);

    auto v = [](uint32_t h) { return (float)((h & 0xFFFF) / 65535.0f) * 2.0f - 1.0f; };
    float u = smootherstep(xf);
    float v2 = smootherstep(yf);
    float a = v(h00);
    float b = v(h10);
    float c = v(h01);
    float d = v(h11);
    return lerp(lerp(a, b, u), lerp(c, d, u), v2);
}

float Terrain::fbm(float x, float y) const
{
    float total = 0.0f;
    float amplitude = 1.0f;
    float frequency = settings_.scale;
    float maxAmp = 0.0f;
    for (int o = 0; o < settings_.octaves; ++o)
    {
        total += noise(x * frequency, y * frequency) * amplitude;
        maxAmp += amplitude;
        amplitude *= settings_.persistence;
        frequency *= settings_.lacunarity;
    }
    return maxAmp > 0.0f ? total / maxAmp : 0.0f;
}

void Terrain::generate()
{
    const int w = settings_.width;
    heights_.assign((size_t)w * w, 0.0f);

    for (int z = 0; z < w; ++z)
    {
        for (int x = 0; x < w; ++x)
        {
            float nx = (float)x / (w - 1);
            float nz = (float)z / (w - 1);
            float h = fbm(nx, nz);
            heights_[(size_t)z * w + x] = settings_.baseHeight + h * settings_.maxHeight;
        }
    }

    // Build mesh.
    auto md = std::make_shared<MeshData>();
    const float step = settings_.size / (w - 1);
    const float half = settings_.size * 0.5f;

    md->positions.resize((size_t)w * w * 3);
    md->uvs.resize((size_t)w * w * 2);
    md->normals.resize((size_t)w * w * 3);

    for (int z = 0; z < w; ++z)
    {
        for (int x = 0; x < w; ++x)
        {
            size_t idx = (size_t)z * w + x;
            md->positions[idx * 3 + 0] = (float)x * step - half;
            md->positions[idx * 3 + 1] = heights_[idx];
            md->positions[idx * 3 + 2] = (float)z * step - half;
            md->uvs[idx * 2 + 0] = (float)x / (w - 1);
            md->uvs[idx * 2 + 1] = (float)z / (w - 1);
        }
    }

    // Indices (two triangles per grid cell).
    md->indices.reserve((size_t)(w - 1) * (w - 1) * 6);
    for (int z = 0; z < w - 1; ++z)
    {
        for (int x = 0; x < w - 1; ++x)
        {
            uint32_t a = (uint32_t)(z * w + x);
            uint32_t b = (uint32_t)(z * w + x + 1);
            uint32_t c = (uint32_t)((z + 1) * w + x);
            uint32_t d = (uint32_t)((z + 1) * w + x + 1);
            md->indices.push_back(a);
            md->indices.push_back(c);
            md->indices.push_back(b);
            md->indices.push_back(b);
            md->indices.push_back(c);
            md->indices.push_back(d);
        }
    }

    // Normals via finite differences.
    for (int z = 0; z < w; ++z)
    {
        for (int x = 0; x < w; ++x)
        {
            float hL = (x > 0) ? heights_[(size_t)z * w + (x - 1)] : heights_[(size_t)z * w + x];
            float hR = (x < w - 1) ? heights_[(size_t)z * w + (x + 1)] : heights_[(size_t)z * w + x];
            float hD = (z > 0) ? heights_[(size_t)(z - 1) * w + x] : heights_[(size_t)z * w + x];
            float hU = (z < w - 1) ? heights_[(size_t)(z + 1) * w + x] : heights_[(size_t)z * w + x];
            Vec3 n(hL - hR, 2.0f * step, hD - hU);
            n = n.normalized();
            size_t idx = (size_t)z * w + x;
            md->normals[idx * 3 + 0] = n.x;
            md->normals[idx * 3 + 1] = n.y;
            md->normals[idx * 3 + 2] = n.z;
        }
    }

    md->computeBounds();
    mesh_ = md;
    generated_ = true;
}

float Terrain::heightAt(float x, float z) const
{
    if (!generated_ || settings_.width < 2)
        return settings_.baseHeight;
    const float half = settings_.size * 0.5f;
    const float step = settings_.size / (settings_.width - 1);
    float gx = (x + half) / step;
    float gz = (z + half) / step;
    int x0 = (int)std::floor(gx);
    int z0 = (int)std::floor(gz);
    float fx = gx - x0;
    float fz = gz - z0;

    auto sample = [&](int gx2, int gz2) -> float {
        gx2 = clamp(gx2, 0, settings_.width - 1);
        gz2 = clamp(gz2, 0, settings_.width - 1);
        return heights_[(size_t)gz2 * settings_.width + gx2];
    };

    float h00 = sample(x0, z0);
    float h10 = sample(x0 + 1, z0);
    float h01 = sample(x0, z0 + 1);
    float h11 = sample(x0 + 1, z0 + 1);
    return lerp(lerp(h00, h10, fx), lerp(h01, h11, fx), fz);
}

Vec3 Terrain::normalAt(float x, float z) const
{
    if (!generated_ || settings_.width < 2)
        return Vec3(0, 1, 0);
    const float eps = settings_.size / (settings_.width - 1) * 0.5f;
    float hL = heightAt(x - eps, z);
    float hR = heightAt(x + eps, z);
    float hD = heightAt(x, z - eps);
    float hU = heightAt(x, z + eps);
    return Vec3(hL - hR, 2.0f * eps, hD - hU).normalized();
}

} // namespace love3d
