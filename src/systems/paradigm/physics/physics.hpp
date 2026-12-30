// paradigm/physics/physics.hpp
#pragma once

#include <entt/entt.hpp>
#include "collision/collision.hpp"
#include "kinematics/kinematics.hpp"
#include "rigid_body/rigid_body.hpp"




namespace paradigm::physics {
    enum class MotionType : uint8_t { Static, Kinematic, Dynamic };

    struct PhysicsBody
    {
        uint32_t jolt_body_id 0xFFFFFFFF;
        MotionType motionType = MotionType::Dynamic;
        float friction = 0.5f;
        float restitution = 0.0f;
    };

    struct BoxCollider
    {
        glm::vec3 half_extents{0.5f, 0.5f, 0.5f};
    };

    void init();
    void shutdown();

    // Creates a Jolt body for an entity with Transform + RigidBody + Collider
    void create_body(entt::registry& registry, entt::entity entity, const glm::vec3& half_extents = {0.5f, 0.5f, 0.5f});

    // Runs Sync-In -> Step -> Sync-Out
    void step(entt::registry& registry, float dt);

    void optimize_broad_phase();
}
