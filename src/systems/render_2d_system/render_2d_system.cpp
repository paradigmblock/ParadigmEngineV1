#include "./render_2d_system.hpp"

void Render2DSystem::DrawBoxes(entt::registry& registry, SDL_Renderer* renderer)
{
/*	auto view = registry.view<PhysicsSystem::TransformComponent, DrawBoxComponent>();
	for(auto [entity, transform, box] : view.each())
	{
		SDL_FRect rect
		{
			transform.position.x,
			transform.position.y,
			box.size.x,
			box.size.y
		};

		SDL_SetRenderDrawColor(renderer, box.color.r, box.color.g, box.color.b, box.color.a);
		SDL_RenderFillRect(renderer, &rect);
	}
*/
}
