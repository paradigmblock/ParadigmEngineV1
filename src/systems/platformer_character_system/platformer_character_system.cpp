/*#include "./platformer_character_system.hpp"

void PlatformerCharacterSystem::ControlPlatformerCharacters(entt::registry& registry, float dt)
{
/*	auto view = registry.view<ControlPlatformerCharacterComponent, PhysicsSystem::TransformComponent>();

	float moveX = InputSystem::GetHorizontalAxis();
	float moveY = InputSystem::GetVerticalAxis();
	glm::vec3 inputDir{ moveX, moveY, 0.0f };

	if(glm::length(inputDir) > 0.0f)
	{
		inputDir = glm::normalize(inputDir);
	}

	for(auto [entity, control, transform] : view.each())
	{
		transform.acceleration += inputDir * control.movementAcceleration; //apply acceleration in the input direction

		if(float speed = glm::length(transform.velocity); speed > control.maxSpeed) //clamp speed if over max speed
			transform.velocity = (transform.velocity / speed) * control.maxSpeed; //normalize then scale to max

		if(float acceleration = glm::length(transform.acceleration); acceleration > control.maxAcceleration) //clamp acceleration when over max accleration
			transform.acceleration = (transform.acceleration / acceleration) * control.maxAcceleration; //normalize then scale to max acceleration
	
		transform.acceleration.y += 64.0f * 9.81f;

		

		if(float speed = glm::length(transform.velocity); speed > 0.0f) //apply friction
		{
			float drop = speed * control.coeffFriction * dt; //speed to remove
			float newSpeed = std::max(speed - drop, 0.0f);

			transform.velocity *= (newSpeed / speed);
		}

		if(transform.position.y > 570)
		{
			transform.position.y = 570;
			if(transform.velocity.y > 0.0f)
				transform.velocity.y = 0.0f;
		}

		//DEBUG
		SDL_Log("E:%u    P:(%8.2f, %8.2f, %8.2f)    V:(%8.2f, %8.2f, %8.2f)    A:(%8.2f, %8.2f, %8.2f)", entt::to_integral(entity), transform.position.x, transform.position.y, transform.position.z, transform.velocity.x, transform.velocity.y, transform.velocity.z, transform.acceleration.x, transform.acceleration.y, transform.acceleration.z);
	}
}
	*/
