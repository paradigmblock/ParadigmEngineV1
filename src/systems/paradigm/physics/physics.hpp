// paradigm/physics/physics.hpp
#pragma once

#include <cstdint>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyInterface.h>

#include "../core/core.hpp"

namespace paradigm::physics {

    namespace Layers {
        static constexpr JPH::ObjectLayer NON_MOVING = 0;
        static constexpr JPH::ObjectLayer MOVING = 1;
    }

    struct PhysicsBody {
        uint32_t jolt_body_id = 0xFFFFFFFF;
        float friction = 0.5f;
        float restitution = 0.0f;
    };

    struct BoxCollider {
        glm::vec3 half_extents{0.5f, 0.5f, 0.5f};
    };

    void init();
    void shutdown();

    void init_static_bodies(entt::registry& registry);
    void step(float dt);
    void optimize_broad_phase();

    JPH::BodyInterface& get_body_interface();

    struct SweepHit {
        bool hit = false;
        float fraction = 1.0f;       // 0.0 (immediate hit) to 1.0 (no hit)
        glm::vec3 normal{0.0f};      // surface normal pointing out of what we hit
        uint32_t body_id = 0xFFFFFFFF;
    };

    SweepHit sweep_box(
        const glm::vec3& half_extents,
        const glm::vec3& start_pos,
        const glm::quat& rotation,
        const glm::vec3& delta,
        uint32_t ignore_body_id = 0xFFFFFFFF
    );
}
