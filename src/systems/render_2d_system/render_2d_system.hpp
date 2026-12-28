#pragma once
#include <SDL3/SDL.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
//#include "../physics_system/physics_system.hpp"

namespace Render2DSystem
{
	struct DrawBoxComponent
	{
		glm::vec3 size{0.0f, 0.0f, 0.0f};
		SDL_Color color{255, 255, 255, 255};
	};

	void DrawBoxes(entt::registry& registry, SDL_Renderer* renderer);
}
