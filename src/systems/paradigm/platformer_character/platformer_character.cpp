///src/systems/platformer_character/platformer_character.hpp
#include "./platformer_character.hpp"

void paradigm::platformer_character::update(entt::registry& registry, float dt)
{
	auto view = registry.view<PlatformerCharacter, paradigm::physics::rigid_body::RigidBody>();
	for(auto [entity, character, rb] : view.each())
	{
		// 1. Target horizontal velocity based on input
		float target_vx = character.move_x * character.max_speed;
		float current_vx = rb.linear_velocity.x;
		float vx_diff = target_vx - current_vx;

		// Use acceleration when moving, friction when stopping
		float rate = (character.move_x != 0.0f) ? character.accel : character.friction;

		// Clamp the velocity change so we don't overshoot target_vx
		float max_delta_v = rate * dt;
		float delta_v = glm::clamp(vx_diff, -max_delta_v, max_delta_v);

		// Convert desired delta_v into a force (F = m * a = m * delta_v / dt)
		if (dt > 0.0f) 
		{
		    rb.pending_force.x += (delta_v / dt) * rb.mass;
		}

		// 2. Jump (instant impulse)
		if (character.wants_jump) 
		{
		    rb.pending_impulse.y -= character.jump_impulse * rb.mass;
		}

		// Consume one-shot jump input
		character.wants_jump = false;
	}
}
