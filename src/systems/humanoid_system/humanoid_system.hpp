#pragma once
#include <glm/glm.hpp>
#include <entt/entt.hpp>
#include <SDL3/SDL.h>
#include "../physics_system/physics_system.hpp"
#include "../input_system/input_system.hpp"

namespace HumanoidSystem
{
	struct ControlHumanoidComponent
	{
		glm::vec3 wishDirection;
	};

	struct HandleHumanoidInputComponent
	{
		
	};

	void ControlHumanoids(entt::registry& registry, float dt);
}
