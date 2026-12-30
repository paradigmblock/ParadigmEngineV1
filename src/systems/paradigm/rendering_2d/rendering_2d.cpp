#include "./rendering_2d.hpp"

void paradigm::rendering_2d::update(entt::registry& registry, SDL_Renderer* renderer)
{
        auto view = registry.view<paradigm::core::Transform, Draw>();
	for(auto [entity, transform, draw] : view.each())
	{
		SDL_FRect rect
		{
			transform.position.x - draw.size.x * 0.5f,
			transform.position.y - draw.size.y * 0.5f,
			draw.size.x,
			draw.size.y
		};

		SDL_SetRenderDrawColor(renderer, draw.color.r, draw.color.g, draw.color.b, draw.color.a);
		SDL_RenderFillRect(renderer, &rect);
	}
}
