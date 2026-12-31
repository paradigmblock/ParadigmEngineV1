#include "rigid_body.hpp"
#include "../physics.hpp"
#include <SDL3/SDL.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

namespace paradigm::physics::rigid_body {

    void init_bodies(entt::registry& registry) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<core::Transform, PhysicsBody, BoxCollider, RigidBody>();

        for (auto [entity, transform, body, collider, rb] : view.each()) {
            if (body.jolt_body_id != 0xFFFFFFFF) continue;

            JPH::BoxShapeSettings shape_settings(
                JPH::Vec3(collider.half_extents.x, collider.half_extents.y, collider.half_extents.z)
            );
            auto shape_result = shape_settings.Create();
            if (shape_result.HasError()) {
                SDL_Log("Jolt shape error: %s", shape_result.GetError().c_str());
                continue;
            }

            JPH::BodyCreationSettings settings(
                shape_result.Get(),
                JPH::RVec3(transform.position.x, transform.position.y, transform.position.z),
                JPH::Quat(transform.rotation.x, transform.rotation.y, transform.rotation.z, transform.rotation.w),
                JPH::EMotionType::Dynamic,
                Layers::MOVING
            );
            settings.mFriction = body.friction;
            settings.mRestitution = body.restitution;
            settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
            settings.mMassPropertiesOverride.mMass = rb.mass;
	    settings.mAllowedDOFs = JPH::EAllowedDOFs::TranslationX
			          | JPH::EAllowedDOFs::TranslationY;
	    settings.mMotionQuality = JPH::EMotionQuality::LinearCast;

            JPH::BodyID id = body_interface.CreateAndAddBody(settings, JPH::EActivation::Activate);
            body.jolt_body_id = id.GetIndexAndSequenceNumber();
        }
    }

    void sync_in(entt::registry& registry) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<PhysicsBody, RigidBody>();

        for (auto [entity, body, rb] : view.each()) {
            if (body.jolt_body_id == 0xFFFFFFFF) continue;
            JPH::BodyID id(body.jolt_body_id);

            if (glm::length(rb.pending_force) > 0.0f) {
                body_interface.AddForce(id, JPH::Vec3(rb.pending_force.x, rb.pending_force.y, rb.pending_force.z));
                rb.pending_force = glm::vec3{0.0f};
            }
            if (glm::length(rb.pending_impulse) > 0.0f) {
                body_interface.AddImpulse(id, JPH::Vec3(rb.pending_impulse.x, rb.pending_impulse.y, rb.pending_impulse.z));
                rb.pending_impulse = glm::vec3{0.0f};
            }
        }
    }

    void sync_out(entt::registry& registry) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<core::Transform, PhysicsBody, RigidBody>();

        for (auto [entity, transform, body, rb] : view.each()) {
            if (body.jolt_body_id == 0xFFFFFFFF) continue;
            JPH::BodyID id(body.jolt_body_id);

            JPH::RVec3 pos;
            JPH::Quat rot;
            body_interface.GetPositionAndRotation(id, pos, rot);
            transform.position = { (float)pos.GetX(), (float)pos.GetY(), (float)pos.GetZ() };
            transform.rotation = glm::quat(rot.GetW(), rot.GetX(), rot.GetY(), rot.GetZ());

            JPH::Vec3 vel = body_interface.GetLinearVelocity(id);
            rb.linear_velocity = { vel.GetX(), vel.GetY(), vel.GetZ() };
        }
    }
}
