#include "infantry_character.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

#include "../core/core.hpp"
#include "../physics/physics.hpp"
#include "../physics/kinematics/kinematics.hpp"

namespace paradigm::infantry_character
{
	void update(entt::registry& registry, float dt, float mouse_dx, float mouse_dy)
	{
		const bool* keys = SDL_GetKeyboardState(nullptr);

		auto view = registry.view<
			InfantryCharacter,
			paradigm::physics::kinematics::KinematicBody,
			paradigm::physics::PhysicsBody,
			paradigm::physics::BoxCollider
		>();

		for (auto [entity, character, kinematic, body, collider] : view.each())
		{
			// 1. Update yaw / pitch from relative mouse motion
			character.yaw   += mouse_dx * character.mouse_sens;
			character.pitch -= mouse_dy * character.mouse_sens;
			character.pitch  = std::clamp(character.pitch, -89.0f, 89.0f);

			// 2. Keep the physics/kinematic body upright (yaw only, no pitch tilt)
			glm::quat q_yaw = glm::angleAxis(glm::radians(character.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
			kinematic.target_rotation = q_yaw;

			// 3. Flat XZ movement basis from yaw ONLY (Option B: 0° = +Z, +90° = +X)
			glm::vec3 forward_flat = q_yaw * glm::vec3(0.0f, 0.0f, 1.0f);
			glm::vec3 right_flat   = q_yaw * glm::vec3(1.0f, 0.0f, 0.0f);

			glm::vec3 move_dir(0.0f);
			if (keys[SDL_SCANCODE_W]) move_dir += forward_flat;
			if (keys[SDL_SCANCODE_S]) move_dir -= forward_flat;
			if (keys[SDL_SCANCODE_D]) move_dir += right_flat;
			if (keys[SDL_SCANCODE_A]) move_dir -= right_flat;

			if (glm::length(move_dir) > 0.0f)
				move_dir = glm::normalize(move_dir);

			float speed = glm::length(glm::vec2(character.velocity.x, character.velocity.z));
			if(speed > 0.0f)
			{
				float drop = speed * character.friction * dt;
				float new_speed = std::max(0.0f, speed - drop);
				float scale = new_speed / speed;
				character.velocity.x *= scale;
				character.velocity.z *= scale;
			}

			glm::vec3 wish_vel = move_dir * character.move_speed;

			if(glm::length(move_dir) > 0.0f)
			{
				float blend = std::min(1.0f, character.acceleration * dt);
				character.velocity.x += (wish_vel.x - character.velocity.x) * blend;
				character.velocity.z += (wish_vel.z - character.velocity.z) * blend;
			}


			// 4. Jump & gravity
			if (character.grounded && keys[SDL_SCANCODE_SPACE])
			{
				character.velocity.y = character.jump_speed;
				character.grounded   = false;
			}
			character.velocity.y += character.gravity * dt;

			// 5. Sweep-and-slide collision resolution against static Jolt bodies
			glm::vec3 pos       = kinematic.target_position;
			glm::vec3 remaining = character.velocity * dt;
			character.grounded  = false;

			const int max_bounces = 3;
			const float skin      = 0.01f;
			const glm::quat upright_rot{ 1.0f, 0.0f, 0.0f, 0.0f };

			for (int i = 0; i < max_bounces; ++i)
			{
				if (glm::length(remaining) < 1e-5f) break;

				auto hit = paradigm::physics::sweep_box(
					collider.half_extents,
					pos,
					upright_rot,
					remaining,
					body.jolt_body_id
				);

				if (!hit.hit)
				{
					pos += remaining;
					break;
				}

				// Advance to hit point minus a tiny skin offset
				float move_frac = std::max(0.0f, hit.fraction - skin);
				pos += remaining * move_frac;

				// Ground check: surface normal pointing upward (+Y)
				if (hit.normal.y > 0.7f)
				{
					character.grounded   = true;
					character.velocity.y = 0.0f;
				}

				// Slide remaining delta and velocity along the hit plane
				remaining = remaining * (1.0f - move_frac);
				remaining -= hit.normal * glm::dot(remaining, hit.normal);

				float vel_into = glm::dot(character.velocity, hit.normal);
				if (vel_into < 0.0f)
					character.velocity -= hit.normal * vel_into;
			}

			kinematic.target_position = pos;
		}
	}

	void sync_camera(entt::registry& registry, entt::entity player, entt::entity camera)
	{
		const auto& p_transform = registry.get<paradigm::core::Transform>(player); //grab transform of player
		const auto& p_char      = registry.get<InfantryCharacter>(player); //grab infantryCharacter component
		auto& c_transform       = registry.get<paradigm::core::Transform>(camera); //grab the trasnform of camera

		glm::quat q_yaw   = glm::angleAxis(glm::radians(p_char.yaw),   glm::vec3(0.0f, 1.0f, 0.0f));
		glm::quat q_pitch = glm::angleAxis(glm::radians(p_char.pitch), glm::vec3(1.0f, 0.0f, 0.0f));

		//sync camera transform elements to players transform
		c_transform.position = p_transform.position + glm::vec3(0.0f, p_char.eye_height, 0.0f);
		c_transform.rotation = q_yaw * q_pitch; // world Y first, local X second = no roll
	}
}
