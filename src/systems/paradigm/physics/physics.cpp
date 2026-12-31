// paradigm/physics/physics.cpp
#include "physics.hpp"
#include <SDL3/SDL.h>
#include <memory>
#include <thread>

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Body/BodyFilter.h>

namespace paradigm::physics {

    // ---------------------------------------------------------
    // Jolt Layer Setup (internal to physics.cpp)
    // ---------------------------------------------------------
    namespace BroadPhaseLayers {
        static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
        static constexpr JPH::BroadPhaseLayer MOVING(1);
        static constexpr JPH::uint NUM_LAYERS(2);
    }

    class ObjectLayerPairFilterImpl : public JPH::ObjectLayerPairFilter {
    public:
        bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override {
            switch (inObject1) {
                case Layers::NON_MOVING:
                    return inObject2 == Layers::MOVING;
                case Layers::MOVING:
                    return true;
                default:
                    return false;
            }
        }
    };

    class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
    public:
        BPLayerInterfaceImpl() {
            mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
            mObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
        }
        JPH::uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }
        JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override {
            return mObjectToBroadPhase[inLayer];
        }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
        const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override {
            switch ((JPH::BroadPhaseLayer::Type)inLayer) {
                case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::NON_MOVING: return "NON_MOVING";
                case (JPH::BroadPhaseLayer::Type)BroadPhaseLayers::MOVING:     return "MOVING";
                default:                                                        return "INVALID";
            }
        }
#endif
    private:
        JPH::BroadPhaseLayer mObjectToBroadPhase[2];
    };

    class ObjectVsBroadPhaseLayerFilterImpl : public JPH::ObjectVsBroadPhaseLayerFilter {
    public:
        bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
            switch (inLayer1) {
                case Layers::NON_MOVING:
                    return inLayer2 == BroadPhaseLayers::MOVING;
                case Layers::MOVING:
                    return true;
                default:
                    return false;
            }
        }
    };

    // ---------------------------------------------------------
    // Jolt World Globals
    // ---------------------------------------------------------
    static std::unique_ptr<JPH::TempAllocatorImpl> temp_allocator;
    static std::unique_ptr<JPH::JobSystemThreadPool> job_system;
    static BPLayerInterfaceImpl broad_phase_layer_interface;
    static ObjectVsBroadPhaseLayerFilterImpl object_vs_broadphase_layer_filter;
    static ObjectLayerPairFilterImpl object_vs_object_layer_filter;
    static JPH::PhysicsSystem physics_system;

    // ---------------------------------------------------------
    // Public API
    // ---------------------------------------------------------
    void init() {
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance = new JPH::Factory();
        JPH::RegisterTypes();

        temp_allocator = std::make_unique<JPH::TempAllocatorImpl>(10 * 1024 * 1024);
        job_system = std::make_unique<JPH::JobSystemThreadPool>(
            JPH::cMaxPhysicsJobs,
            JPH::cMaxPhysicsBarriers,
            std::max(1, (int)std::thread::hardware_concurrency() - 1)
        );

        const JPH::uint cMaxBodies = 1024;
        const JPH::uint cNumBodyMutexes = 0;
        const JPH::uint cMaxBodyPairs = 1024;
        const JPH::uint cMaxContactConstraints = 1024;

        physics_system.Init(
            cMaxBodies,
            cNumBodyMutexes,
            cMaxBodyPairs,
            cMaxContactConstraints,
            broad_phase_layer_interface,
            object_vs_broadphase_layer_filter,
            object_vs_object_layer_filter
        );

        // Positive Y is down in your SDL3 2D screen-space setup
        physics_system.SetGravity(JPH::Vec3(0.0f, 980.0f, 0.0f));
    }

    void shutdown() {
        JPH::UnregisterTypes();
        delete JPH::Factory::sInstance;
        JPH::Factory::sInstance = nullptr;
        job_system.reset();
        temp_allocator.reset();
    }

    JPH::BodyInterface& get_body_interface() {
        return physics_system.GetBodyInterface();
    }

    void init_static_bodies(entt::registry& registry) {
        auto& body_interface = get_body_interface();
        auto view = registry.view<core::Transform, PhysicsBody, BoxCollider>();

        for (auto [entity, transform, body, collider] : view.each()) {
            // Skip anything already initialized by rigid_body or kinematics
            if (body.jolt_body_id != 0xFFFFFFFF) continue;

            JPH::BoxShapeSettings shape_settings(
                JPH::Vec3(collider.half_extents.x, collider.half_extents.y, collider.half_extents.z)
            );
            auto shape_result = shape_settings.Create();
            if (shape_result.HasError()) {
                SDL_Log("Jolt static shape error: %s", shape_result.GetError().c_str());
                continue;
            }

            JPH::BodyCreationSettings settings(
                shape_result.Get(),
                JPH::RVec3(transform.position.x, transform.position.y, transform.position.z),
                JPH::Quat(transform.rotation.x, transform.rotation.y, transform.rotation.z, transform.rotation.w),
                JPH::EMotionType::Static,
                Layers::NON_MOVING
            );
            settings.mFriction = body.friction;
            settings.mRestitution = body.restitution;

            JPH::BodyID id = body_interface.CreateAndAddBody(settings, JPH::EActivation::DontActivate);
            body.jolt_body_id = id.GetIndexAndSequenceNumber();
        }
    }

    void step(float dt) {
        const int collision_steps = 4;
        physics_system.Update(dt, collision_steps, temp_allocator.get(), job_system.get());
    }

    void optimize_broad_phase() {
        physics_system.OptimizeBroadPhase();
    }

    SweepHit sweep_box(
        const glm::vec3& half_extents,
        const glm::vec3& start_pos,
        const glm::quat& rotation,
        const glm::vec3& delta,
        uint32_t ignore_body_id
    ) {
        SweepHit result;
        if (glm::length(delta) < 1e-6f) return result;

        JPH::BoxShape shape(JPH::Vec3(half_extents.x, half_extents.y, half_extents.z));
        JPH::RMat44 start_transform = JPH::RMat44::sRotationTranslation(
            JPH::Quat(rotation.x, rotation.y, rotation.z, rotation.w),
            JPH::RVec3(start_pos.x, start_pos.y, start_pos.z)
        );
        JPH::Vec3 cast_dir(delta.x, delta.y, delta.z);

        JPH::RShapeCast shape_cast(&shape, JPH::Vec3::sReplicate(1.0f), start_transform, cast_dir);
        JPH::ShapeCastSettings settings;
        JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> collector;

        JPH::BodyID ignore_id(ignore_body_id);
        JPH::IgnoreSingleBodyFilter body_filter(ignore_id);

        physics_system.GetNarrowPhaseQuery().CastShape(
            shape_cast,
            settings,
            JPH::RVec3::sZero(),
            collector,
            {},
            {},
            body_filter
        );

        if (collector.HadHit()) {
            const auto& hit = collector.mHit;
            result.hit = true;
            result.fraction = hit.mFraction;
            // Negate penetration axis so normal points from the surface back toward the player
            JPH::Vec3 n = -hit.mPenetrationAxis.Normalized();
            result.normal = { n.GetX(), n.GetY(), n.GetZ() };
            result.body_id = hit.mBodyID2.GetIndexAndSequenceNumber();
        }
        return result;
    }
}
