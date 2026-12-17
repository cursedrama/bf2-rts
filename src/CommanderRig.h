#pragma once
#include <cmath>

// No engine objects here. The game owns the soldier and simulation clock.
struct CommanderRig
{
    bool active = false;
    bool held = false;
    bool waitForRelease = false;
    float x = 0, z = 0, yaw = 0, distance = 55;

    float pitch = 0.96f;
    void tilt(float dy)
    {
        pitch += dy * 0.005f;
        if (pitch < 0.42f) pitch = 0.42f;
        if (pitch > 1.48f) pitch = 1.48f;
    }

    void toggle(bool down, bool allowed, bool controlsHeld)
    {
        const bool edge = down && !held;
        held = down;
        if (!allowed)
        {
            active = waitForRelease = false;
            return;
        }
        if (edge)
        {
            active = !active;
            waitForRelease = !active && controlsHeld;
        }
        if (!controlsHeld) waitForRelease = false;
    }

    void pan(float dt, int forward, int right, float drag, int wheel)
    {
        yaw -= drag * 0.005f;
        if (wheel) distance *= wheel > 0 ? 0.84f : 1.19f;
        if (distance < 12) distance = 12;
        if (distance > 145) distance = 145;
        const float speed = (distance * 0.8f + 8) * (dt > 0.1f ? 0.1f : dt)
                          * (forward && right ? 0.70710678f : 1.0f);
        const float s = std::sin(yaw), c = std::cos(yaw);
        x += speed * (right * c - forward * s);
        z -= speed * (forward * c + right * s);
    }
};
