#pragma once

#include <SDL3/SDL.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

namespace paradigm::rendering_3d
{
    bool init(SDL_Window* window);
    void update(entt::registry& registry, const glm::mat4& view, const glm::mat4& projection);
    void shutdown();
}
