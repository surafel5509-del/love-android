// LOVE3D — spatial audio.
//
// A CPU spatial-audio model: sources emit with a position, velocity and
// volume; the listener has a position and orientation. The CPU helpers compute
// attenuation, panning and delay so the model is testable without an audio
// device. The Android backend maps these to OpenAL/OpenSL.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <cstdint>
#include <string>

namespace love3d
{

struct AudioListener
{
    Vec3 position{0, 0, 0};
    Vec3 forward{0, 0, -1};
    Vec3 up{0, 1, 0};
    Vec3 velocity{0, 0, 0}; // for Doppler (optional)
};

struct AudioSource
{
    std::string name;
    Vec3 position{0, 0, 0};
    Vec3 velocity{0, 0, 0};
    Vec3 direction{0, 0, -1}; // for directional sources
    bool directional = false;
    bool looping = false;
    bool playing = false;

    // Audio properties.
    float volume = 1.0f;
    float pitch = 1.0f;
    float referenceDistance = 1.0f;
    float maxDistance = 50.0f;
    float rolloff = 1.0f; // exponential rolloff factor

    // Latest computed playback parameters (filled by the CPU spatializer).
    float attenuatedVolume = 1.0f;
    Vec3 pan = Vec3(0, 0, 0); // (left-right, front-back) in [-1,1]
    float doppler = 1.0f;
};

// Evaluates spatial audio for a set of sources relative to a listener.
class SpatialAudio
{
public:
    SpatialAudio();

    void setListener(const AudioListener &l);
    const AudioListener &getListener() const { return listener_; }

    void addSource(const AudioSource &s);
    AudioSource &getSource(size_t i) { return sources_[i]; }
    const std::vector<AudioSource> &getSources() const { return sources_; }
    size_t getSourceCount() const { return sources_.size(); }
    void clearSources();

    // Recompute attenuation/panning/doppler for all playing sources based on
    // the current listener. Returns the number of sources processed.
    size_t update();

private:
    AudioListener listener_;
    std::vector<AudioSource> sources_;
};

} // namespace love3d
