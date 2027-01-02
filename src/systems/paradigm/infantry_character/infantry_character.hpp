#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace paradigm::infantry_character
{
    struct InfantryCharacter
    {
        float yaw        = 0.0f;   // degrees, 0° = +Z, +90° = +X
        float pitch      = 0.0f;   // degrees, clamped to [-89, 89]
        float eye_height = 26.0f;  // offset above transform.position
        float acceleration = 100.0f;
        float friction = 300.0f;
        float move_speed = 200.0f;
        float jump_speed = 700.0f;
        float gravity    = -1200.0f;
        float mouse_sens = 0.12f;

        glm::vec3 velocity = { 0.0f, 0.0f, 0.0f };
        bool grounded      = false;
    };

    // Updates yaw/pitch, runs WASD + jump/gravity, resolves sweep_box collisions,
    // and writes the upright pose into KinematicBody.
    void update(entt::registry& registry, float dt, float mouse_dx, float mouse_dy);

    // Syncs a separate camera entity's Transform to the player's eye position + full look rotation.
    void sync_camera(entt::registry& registry, entt::entity player, entt::entity camera);
}
