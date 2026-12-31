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
		glm::vec3 linear_velocity{0.0f};
		glm::vec3 pending_force{0.0f};
		glm::vec3 pending_impulse{0.0f};
	};

	void init_bodies(entt::registry& registry);
	void sync_in(entt::registry& registry);
	void sync_out(entt::registry& registry);

}
