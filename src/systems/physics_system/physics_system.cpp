#include "./physics_system.hpp"
#include <SDL3/SDL.h>

void PhysicsSystem::Update(entt::registry& registry, float dt)
{	
	auto view = registry.view<TransformComponent>();

	for(auto [entity, transform] : view.each())
	{
		transform.velocity += transform.acceleration * dt;	
		transform.position += transform.velocity * dt;
		transform.acceleration = glm::vec3{0.0f, 0.0f, 0.0f};
		//SDL_Log("Position: (%f, %f, %f)", transform.position.x, transform.position.y, transform.position.z);

	}
}
