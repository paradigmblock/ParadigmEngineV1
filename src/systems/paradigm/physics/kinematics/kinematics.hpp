// paradigm/physics/kinematics/kinematics.hpp
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <entt/entt.hpp>

namespace paradigm::physics::kinematics {
    struct KinematicBody {
        // Optional: gameplay scripts write where they want the body to move next
        glm::vec3 target_position{0.0f};
        glm::quat target_rotation{1.0f, 0.0f, 0.0f, 0.0f};
    };

    void init_bodies(entt::registry& registry);
    void sync_in(entt::registry& registry, float dt);
    void sync_out(entt::registry& registry);
}
