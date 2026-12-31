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
		float jump_impulse = 300.0f;
		bool grounded = false;
		float gravity = 980.0f;
		glm::vec2 velocity{0.0f};
	};
	
	struct PlatformerCharacterGround
	{
		float acceleration = 1500.0f;
		float friction = 1000.0f;
	};

	struct PlatformerCharacterAir
	{
		float acceleration = 800.0f;
		float friction = 150.0f;
	};

	void update(entt::registry& registry, float dt);
}
