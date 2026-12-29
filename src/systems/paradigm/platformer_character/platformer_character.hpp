#pragma once
#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <SDL3/SDL.h>
#include <iostream>
#include "../core/core.hpp"
#include "../physics/rigid_body/rigid_body.hpp"

namespace paradigm::platformer_character
{
	struct PlatformerCharacter
	{
		float move_x = 0.0f;
		bool wants_jump = false;

		float max_speed = 8.0f;
		float accel = 60.0f;
		float friction = 40.0f;
		float jump_impulse = 10.0f;
	
		bool grounded = false;
	};

	void update(entt::registry& registry, float dt);
}
