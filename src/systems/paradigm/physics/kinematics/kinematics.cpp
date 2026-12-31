// paradigm/physics/kinematics/kinematics.cpp
#include "kinematics.hpp"
#include "../physics.hpp"
#include <SDL3/SDL.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

namespace paradigm::physics::kinematics {

    void init_bodies(entt::registry& registry) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<core::Transform, PhysicsBody, BoxCollider, KinematicBody>();

        for (auto [entity, transform, body, collider, kin] : view.each()) {
            if (body.jolt_body_id != 0xFFFFFFFF) continue;

            JPH::BoxShapeSettings shape_settings(
                JPH::Vec3(collider.half_extents.x, collider.half_extents.y, collider.half_extents.z)
            );
            auto shape_result = shape_settings.Create();
            if (shape_result.HasError()) {
                SDL_Log("Jolt kinematic shape error: %s", shape_result.GetError().c_str());
                continue;
            }

            JPH::BodyCreationSettings settings(
                shape_result.Get(),
                JPH::RVec3(transform.position.x, transform.position.y, transform.position.z),
                JPH::Quat(transform.rotation.x, transform.rotation.y, transform.rotation.z, transform.rotation.w),
                JPH::EMotionType::Kinematic,
                Layers::MOVING
            );
            settings.mFriction = body.friction;
            settings.mRestitution = body.restitution;

            // Initialize target to spawn transform so it doesn't snap to (0,0,0) on frame 1
            kin.target_position = transform.position;
            kin.target_rotation = transform.rotation;

            JPH::BodyID id = body_interface.CreateAndAddBody(settings, JPH::EActivation::Activate);
            body.jolt_body_id = id.GetIndexAndSequenceNumber();
        }
    }

    void sync_in(entt::registry& registry, float dt) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<PhysicsBody, KinematicBody>();

        for (auto [entity, body, kin] : view.each()) {
            if (body.jolt_body_id == 0xFFFFFFFF) continue;
            JPH::BodyID id(body.jolt_body_id);

            body_interface.MoveKinematic(
                id,
                JPH::RVec3(kin.target_position.x, kin.target_position.y, kin.target_position.z),
                JPH::Quat(kin.target_rotation.x, kin.target_rotation.y, kin.target_rotation.z, kin.target_rotation.w),
                dt
            );
        }
    }

    void sync_out(entt::registry& registry) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<core::Transform, PhysicsBody, KinematicBody>();

        for (auto [entity, transform, body, kin] : view.each()) {
            if (body.jolt_body_id == 0xFFFFFFFF) continue;
            JPH::BodyID id(body.jolt_body_id);

            JPH::RVec3 pos;
            JPH::Quat rot;
            body_interface.GetPositionAndRotation(id, pos, rot);
            transform.position = { (float)pos.GetX(), (float)pos.GetY(), (float)pos.GetZ() };
            transform.rotation = glm::quat(rot.GetW(), rot.GetX(), rot.GetY(), rot.GetZ());
        }
    }
}
