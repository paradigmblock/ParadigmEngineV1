///src/systems/paradigm/physics/rigid_body/rigid_body.hpp
#pragma once
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <cstdint>

namespace paradigm::physics::rigid_body
{
	struct RigidBody	
	{
		float mass = 1.0f;
		float friction = 0.5f;
		float restitution = 0.0f;
		bool is_static = false;

		glm::vec3 linear_velocity{0.0f};
		glm::vec3 pending_force{0.0f};
		glm::vec3 pending_impulse{0.0f};

		uint32_t jolt_body_id = 0xFFFFFFFF;
	};
}
