#include "./humanoid_system.hpp"

void HumanoidSystem::ControlHumanoids(entt::registry& registry, float dt)
{
	auto view = registry.view<ControlHumanoidComponent, PhysicsSystem::TransformComponent>();

	float moveX = InputSystem::GetHorizontalAxis();
	float moveY = InputSystem::GetVerticalAxis();
	glm::vec3 inputDir{ moveX, moveY, 0.0f };

	if(glm::length(inputDir) > 0.0f)
	{
		inputDir = glm::normalize(inputDir);
	}

	for(auto [entity, control, transform] : view.each())
	{
		float speed = 200.0f;
		transform.velocity = inputDir * speed;
		//SDL_Log("entity: %d,  humanoid wish direction: (%f, %f, %f)", entt::to_integral(entity), control.wishDirection.x, control.wishDirection.y, control.wishDirection.z);
	}
}
