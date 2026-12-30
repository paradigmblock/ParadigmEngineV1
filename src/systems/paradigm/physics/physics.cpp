// paradigm/physics/physics.cpp
#include "physics.hpp"
#include "../core/core.hpp" // Transform

// Jolt headers live ONLY here
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

#include <memory>

namespace paradigm::physics {

    namespace {
        // Basic collision layers required by Jolt
        namespace Layers {
            static constexpr JPH::ObjectLayer NON_MOVING = 0;
            static constexpr JPH::ObjectLayer MOVING = 1;
            static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
        }

        class ObjectLayerPairFilterImpl : public JPH::ObjectLayerPairFilter {
        public:
            bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override {
                if (a == Layers::NON_MOVING) return b == Layers::MOVING;
                return true; // MOVING collides with everything
            }
        };

        class BPLayerInterfaceImpl : public JPH::BroadPhaseLayerInterface {
        public:
            BPLayerInterfaceImpl() {
                m_object_to_bp[Layers::NON_MOVING] = JPH::BroadPhaseLayer(0);
                m_object_to_bp[Layers::MOVING]     = JPH::BroadPhaseLayer(1);
            }
            JPH::uint GetNumBroadPhaseLayers() const override { return 2; }
            JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer layer) const override {
                return m_object_to_bp[layer];
            }
        private:
            JPH::BroadPhaseLayer m_object_to_bp[Layers::NUM_LAYERS];
        };

        class ObjectVsBroadPhaseLayerFilterImpl : public JPH::ObjectVsBroadPhaseLayerFilter {
        public:
            bool ShouldCollide(JPH::ObjectLayer a, JPH::BroadPhaseLayer b) const override {
                if (a == Layers::NON_MOVING) return b == JPH::BroadPhaseLayer(1);
                return true;
            }
        };

        // Hidden Jolt state owned solely by physics.cpp
        struct JoltState {
            std::unique_ptr<JPH::TempAllocatorImpl> temp_allocator;
            std::unique_ptr<JPH::JobSystemThreadPool> job_system;
            BPLayerInterfaceImpl bp_interface;
            ObjectVsBroadPhaseLayerFilterImpl obj_vs_bp_filter;
            ObjectLayerPairFilterImpl obj_pair_filter;
            JPH::PhysicsSystem physics_system;
        };

        std::unique_ptr<JoltState> g_state;
    }

    void init() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();

        g_state = std::make_unique<JoltState>();
        g_state->temp_allocator = std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
        g_state->job_system = std::make_unique<JPH::JobSystemThreadPool>(
            JPH::cMaxPhysicsJobs,
            JPH::cMaxPhysicsBarriers,
            std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1)
        );

        g_state->physics_system.Init(
            1024, 0, 1024, 1024,
            g_state->bp_interface,
            g_state->obj_vs_bp_filter,
            g_state->obj_pair_filter
        );
        g_state->physics_system.SetGravity(JPH::Vec3(0.0f, 980.0f, 0.0f));
    }

    void shutdown() {
        g_state.reset();
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
    }

    void create_body(entt::registry& registry, entt::entity entity, const glm::vec3& half_extents) {
        auto& transform = registry.get<core::Transform>(entity);
        auto& rb        = registry.get<rigid_body::RigidBody>(entity);

        // Example: default 1x1x1 box (replace half-extents with your Collider component)
        JPH::BoxShapeSettings shape_settings(JPH::Vec3(half_extents.x, half_extents.y, half_extents.z));
        auto shape_result = shape_settings.Create();
        if (shape_result.HasError()) return;

        JPH::EMotionType motion_type = rb.is_static
            ? JPH::EMotionType::Static
            : JPH::EMotionType::Dynamic;
        JPH::ObjectLayer layer = rb.is_static ? Layers::NON_MOVING : Layers::MOVING;

        JPH::BodyCreationSettings settings(
            shape_result.Get(),
            JPH::RVec3(transform.position.x, transform.position.y, transform.position.z),
            JPH::Quat::sIdentity(),
            motion_type,
            layer
        );
        settings.mFriction = rb.friction;
        settings.mRestitution = rb.restitution;

        if (!rb.is_static) 
        {
            settings.mOverrideMassProperties = JPH::EOverrideMassProperties::CalculateInertia;
            settings.mMassPropertiesOverride.mMass = (rb.mass > 0.0f) ? rb.mass : 1.0f;
            settings.mMotionQuality = JPH::EMotionQuality::LinearCast;
        }

        JPH::BodyInterface& body_interface = g_state->physics_system.GetBodyInterface();
        JPH::BodyID id = body_interface.CreateAndAddBody(
            settings, 
            rb.is_static ? JPH::EActivation::DontActivate : JPH::EActivation::Activate
        );
        rb.jolt_body_id = id.GetIndexAndSequenceNumber();

        SDL_Log("Body created: id=%u valid=%d static=%d pos=(%.1f, %.1f, %.1f)",
        id.GetIndexAndSequenceNumber(), !id.IsInvalid(), rb.is_static,
        transform.position.x, transform.position.y, transform.position.z);
    }

    void optimize_broad_phase()
    {
        g_state->physics_system.OptimizeBroadPhase();
    }

    void step(entt::registry& registry, float dt) {
        JPH::BodyInterface& body_interface = g_state->physics_system.GetBodyInterface();

        // 1. Sync-In: push any kinematic/external changes here if needed

        // 2. Step the simulation
        constexpr int collision_steps = 2;

        auto view = registry.view<core::Transform, rigid_body::RigidBody>();
        for (auto [entity, transform, rb] : view.each()) {
            if (rb.is_static || rb.jolt_body_id == 0xFFFFFFFF) continue;

            JPH::BodyID id(rb.jolt_body_id);

            if (glm::length(rb.pending_force) > 0.0f) {
                body_interface.AddForce(
                    id,
                    JPH::Vec3(rb.pending_force.x, rb.pending_force.y, rb.pending_force.z)
                );
                rb.pending_force = glm::vec3{0.0f}; // clear after consuming
            }

            if (glm::length(rb.pending_impulse) > 0.0f) {
                body_interface.AddImpulse(
                    id,
                    JPH::Vec3(rb.pending_impulse.x, rb.pending_impulse.y, rb.pending_impulse.z)
                );
                rb.pending_impulse = glm::vec3{0.0f}; // clear after consuming
            }
        }

        g_state->physics_system.Update(
            dt, collision_steps,
            g_state->temp_allocator.get(),
            g_state->job_system.get()
        );

        // 3. Sync-Out: copy Jolt positions back to EnTT Transform
        view = registry.view<core::Transform, rigid_body::RigidBody>();
        for (auto [entity, transform, rb] : view.each()) {
            if (rb.is_static || rb.jolt_body_id == 0xFFFFFFFF) continue;
                JPH::BodyID id(rb.jolt_body_id);

                JPH::RVec3 pos = body_interface.GetCenterOfMassPosition(id);
                transform.position.x = static_cast<float>(pos.GetX());
                transform.position.y = static_cast<float>(pos.GetY());
                transform.position.z = static_cast<float>(pos.GetZ());

                JPH::Vec3 vel = body_interface.GetLinearVelocity(id);
                rb.linear_velocity.x = vel.GetX();
                rb.linear_velocity.y = vel.GetY();
                rb.linear_velocity.z = vel.GetZ();
        }

    }
}
