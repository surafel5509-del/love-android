// LOVE3D — tests for particles, input, audio, AI.
// Zlib license.
#include "test_framework.h"
#include "love3d/render/Particles.h"
#include "love3d/input/Input.h"
#include "love3d/audio/Audio.h"
#include "love3d/ai/AI.h"

using namespace love3d;

// ---- Particles ----------------------------------------------------------

TEST(particles_spawn_and_count)
{
    ParticleSystem ps;
    ps.setMaxParticles(64);
    Emitter e;
    e.rate = 0;
    e.lifetime = 1.0f;
    ps.addEmitter(e);

    size_t before = ps.getParticleCount();
    ps.spawn(e);
    CHECK_EQ(ps.getParticleCount(), before + 1);
    CHECK_EQ(ps.aliveCount(), (size_t)1);
}

TEST(particles_update_applies_gravity)
{
    ParticleSystem ps;
    ps.setMaxParticles(64);
    Emitter e;
    e.rate = 0;
    e.gravity = Vec3(0, -10, 0);
    e.lifetime = 10.0f;
    ps.addEmitter(e);
    ps.spawn(e);

    // Particle starts at emitter position with zero-ish velocity.
    float y0 = ps.getParticles()[0].position.y;
    ps.update(0.1f);
    CHECK(ps.getParticles()[0].position.y < y0); // fell
}

TEST(particles_lifetime_expiry)
{
    ParticleSystem ps;
    ps.setMaxParticles(64);
    Emitter e;
    e.rate = 0;
    e.lifetime = 0.5f;
    ps.addEmitter(e);
    ps.spawn(e);

    CHECK_EQ(ps.aliveCount(), (size_t)1);
    ps.update(0.6f);
    CHECK_EQ(ps.aliveCount(), (size_t)0);
    ps.compact();
    CHECK_EQ(ps.getParticleCount(), (size_t)0);
}

TEST(particles_emission_rate)
{
    ParticleSystem ps;
    ps.setMaxParticles(1000);
    Emitter e;
    e.rate = 100.0f;
    e.lifetime = 5.0f;
    ps.addEmitter(e);
    ps.update(0.1f); // should emit ~10 particles
    CHECK(ps.getParticleCount() >= 9);
}

// ---- Input --------------------------------------------------------------

TEST(input_button_edges)
{
    InputManager im;
    im.pressButton(Button::A);
    CHECK(im.isButtonPressed(Button::A));
    CHECK(im.isButtonHeld(Button::A));
    im.endFrame();
    CHECK(!im.isButtonPressed(Button::A)); // edge cleared
    CHECK(im.isButtonHeld(Button::A));     // held persists
    im.releaseButton(Button::A);
    CHECK(!im.isButtonHeld(Button::A));
}

TEST(input_axis)
{
    InputManager im;
    im.setAxis(InputAxis::LEFT_X, 0.75f);
    CHECK_NEAR(im.getAxis(InputAxis::LEFT_X), 0.75f, 1e-5);
}

TEST(input_touch)
{
    InputManager im;
    TouchPoint t;
    t.id = 1;
    t.position = Vec3(0.5f, -0.3f, 0.8f);
    im.addTouch(t);
    CHECK_EQ(im.getState().touches.size(), (size_t)1);

    Vec2 p = im.touchToPointer(t);
    CHECK_NEAR(p.x, 0.5f, 1e-5);
    CHECK_NEAR(p.y, -0.3f, 1e-5);

    im.removeTouch(1);
    CHECK_EQ(im.getState().touches.size(), (size_t)0);
}

TEST(input_pointer)
{
    InputManager im;
    im.setPointer(0.2f, 0.4f, true);
    CHECK(im.getState().pointerDown);
    CHECK_NEAR(im.getState().pointer.x, 0.2f, 1e-5);
    CHECK_NEAR(im.getState().pointer.y, 0.4f, 1e-5);
}

// ---- Audio --------------------------------------------------------------

TEST(audio_spatial_attenuation)
{
    SpatialAudio sa;
    AudioListener listener;
    listener.position = Vec3(0, 0, 0);
    listener.forward = Vec3(0, 0, -1);
    listener.up = Vec3(0, 1, 0);
    sa.setListener(listener);

    AudioSource src;
    src.position = Vec3(0, 0, -5);
    src.volume = 1.0f;
    src.referenceDistance = 1.0f;
    src.maxDistance = 100.0f;
    src.rolloff = 1.0f;
    src.playing = true;
    sa.addSource(src);

    sa.update();
    // Distance 5, ref 1 -> atten = (5/1)^-1 = 0.2
    CHECK_NEAR(sa.getSource(0).attenuatedVolume, 0.2f, 0.02);
}

TEST(audio_directional_source_gain)
{
    SpatialAudio sa;
    AudioListener listener;
    listener.position = Vec3(0, 0, 0);
    listener.forward = Vec3(0, 0, -1);
    listener.up = Vec3(0, 1, 0);
    sa.setListener(listener);

    // Directional source pointing toward the listener.
    AudioSource src;
    src.position = Vec3(0, 0, -10);
    src.direction = Vec3(0, 0, 1); // points toward listener
    src.directional = true;
    src.volume = 1.0f;
    src.referenceDistance = 20.0f; // distance 10 is within ref -> no distance atten
    src.maxDistance = 100.0f;
    src.rolloff = 0.5f;
    src.playing = true;
    sa.addSource(src);

    sa.update();
    CHECK(sa.getSource(0).attenuatedVolume > 0.0f);
    // Facing the listener, gain should be near max for the directional factor.
    CHECK(sa.getSource(0).attenuatedVolume > 0.5f);
}

TEST(audio_paused_source_silent)
{
    SpatialAudio sa;
    AudioListener listener;
    sa.setListener(listener);
    AudioSource src;
    src.position = Vec3(0, 0, 1);
    src.volume = 1.0f;
    src.playing = false;
    sa.addSource(src);
    sa.update();
    CHECK_NEAR(sa.getSource(0).attenuatedVolume, 0.0f, 1e-5);
}

// ---- AI -----------------------------------------------------------------

TEST(ai_state_machine_transitions)
{
    AIStateMachine sm;
    CHECK(sm.getState() == AIState::IDLE);

    bool called = false;
    sm.setState(AIState::CHASE);
    sm.setUpdate(AIState::CHASE, [&](float) { called = true; });
    sm.update(0.1f);
    CHECK(called);
    CHECK(sm.getState() == AIState::CHASE);
}

TEST(ai_state_machine_context)
{
    AIStateMachine sm;
    sm.setContext("targetDist", 4.5f);
    CHECK_NEAR(sm.getContext("targetDist"), 4.5f, 1e-5);
    CHECK_NEAR(sm.getContext("missing", 9.9f), 9.9f, 1e-5);
}

TEST(ai_agent_moves_toward_target)
{
    AIAgent agent;
    agent.position = Vec3(0, 0, 0);
    agent.target = Vec3(10, 0, 0);
    agent.maxSpeed = 5.0f;
    agent.maxForce = 20.0f;

    Vec3 start = agent.position;
    for (int i = 0; i < 50; ++i)
        agent.update(0.1f);
    CHECK(agent.position.x > start.x);
    CHECK(agent.distanceToTarget() < 10.0f);
}

TEST(ai_agent_arrives)
{
    AIAgent agent;
    agent.position = Vec3(0, 0, 0);
    agent.target = Vec3(1, 0, 0);
    agent.arrivalRadius = 0.5f;
    agent.maxSpeed = 5.0f;
    agent.maxForce = 50.0f;

    for (int i = 0; i < 100; ++i)
        agent.update(0.05f);
    CHECK(agent.atTarget());
}

TEST(ai_patrol_cycles)
{
    Patrol patrol;
    patrol.addPoint(Vec3(0, 0, 0));
    patrol.addPoint(Vec3(10, 0, 0));
    patrol.addPoint(Vec3(0, 0, 10));
    patrol.agent.target = patrol.getCurrentTarget();

    CHECK_NEAR(patrol.getCurrentTarget().x, 0.0f, 1e-4);
    patrol.advance();
    CHECK_NEAR(patrol.getCurrentTarget().x, 10.0f, 1e-4);
    patrol.advance();
    CHECK_NEAR(patrol.getCurrentTarget().z, 10.0f, 1e-4);
    patrol.advance(); // wraps
    CHECK_NEAR(patrol.getCurrentTarget().x, 0.0f, 1e-4);
}
