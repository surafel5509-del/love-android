// LOVE3D — spatial audio.
// Zlib license.
#include "love3d/audio/Audio.h"

#include <cmath>

namespace love3d
{

SpatialAudio::SpatialAudio() = default;

void SpatialAudio::setListener(const AudioListener &l) { listener_ = l; }

void SpatialAudio::addSource(const AudioSource &s) { sources_.push_back(s); }

void SpatialAudio::clearSources() { sources_.clear(); }

size_t SpatialAudio::update()
{
    Vec3 listenerPos = listener_.position;
    Vec3 listenerForward = listener_.forward.normalized();
    Vec3 listenerRight = listenerForward.cross(listener_.up.normalized()).normalized();

    size_t processed = 0;
    for (AudioSource &s : sources_)
    {
        if (!s.playing)
        {
            s.attenuatedVolume = 0.0f;
            continue;
        }

        Vec3 toSource = s.position - listenerPos;
        float distance = toSource.length();

        // Directional source: only attenuate if the source points toward the
        // listener.
        float dirGain = 1.0f;
        if (s.directional)
        {
            Vec3 srcDir = s.direction.normalized();
            // The source shines along `direction` (source -> target). The
            // listener-facing vector is -toSource (source -> listener).
            float d = toSource.length() < 1e-6f ? 1.0f : (-toSource.normalized()).dot(srcDir);
            dirGain = clamp(d, 0.0f, 1.0f);
        }

        // Distance attenuation (exponential rolloff).
        float atten = 1.0f;
        if (distance > s.referenceDistance)
        {
            float ratio = distance / s.referenceDistance;
            atten = std::pow(ratio, -s.rolloff);
            // Clamp to the max-distance cutoff.
            if (distance > s.maxDistance)
                atten = 0.0f;
        }

        s.attenuatedVolume = clamp(s.volume * atten * dirGain, 0.0f, 1.0f);

        // Panning: compute the source direction relative to the listener.
        if (distance > 1e-6f)
        {
            Vec3 dir = toSource / distance;
            s.pan = Vec3(dir.dot(listenerRight), -dir.dot(listenerForward), 0.0f);
        }
        else
        {
            s.pan = Vec3(0, 0, 0);
        }

        // Doppler (simplified): pitch shift based on relative velocity along
        // the source-listener axis.
        Vec3 relVel = s.velocity - listener_.velocity;
        float along = relVel.dot(toSource.normalized());
        s.doppler = clamp(1.0f + along * 0.01f, 0.5f, 2.0f);

        ++processed;
    }
    return processed;
}

} // namespace love3d
