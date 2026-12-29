#pragma once
#include <SDL3/SDL.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "../core/core.hpp"

namespace paradigm::rendering_2d
{
	struct Draw
	{
		glm::vec3 size{0.0f, 0.0f, 0.0f};
		SDL_Color color{255, 255, 255, 255};
	};

	void update(entt::registry& registry, SDL_Renderer* renderer);
}
