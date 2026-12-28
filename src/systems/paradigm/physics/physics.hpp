// paradigm/physics/physics.hpp
#pragma once

#include <entt/entt.hpp>
#include "collision/collision.hpp"
#include "kinematics/kinematics.hpp"
#include "rigid_body/rigid_body.hpp"

namespace paradigm::physics {

    void init();
    void shutdown();

    // Creates a Jolt body for an entity with Transform + RigidBody + Collider
    void create_body(entt::registry& registry, entt::entity entity);

    // Runs Sync-In -> Step -> Sync-Out
    void step(entt::registry& registry, float dt);

}
