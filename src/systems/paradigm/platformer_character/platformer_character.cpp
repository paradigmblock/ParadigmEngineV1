// paradigm/platformer_character/platformer_character.cpp
#include "platformer_character.hpp"
#include "../core/core.hpp"
#include "../physics/physics.hpp"
#include "../physics/collision/collision.hpp"
#include "../physics/kinematics/kinematics.hpp"
#include <algorithm>
#include <cmath>

namespace paradigm::platformer_character 
{
	void update(entt::registry& registry, float dt) 
	{
		const float gravity = 980.0f; // Positive Y is down
		const float skin_width = 0.05f; // Tiny gap so we don't start embedded in the floor

		//grab all entities that have transform, physics body
		//box collider, kinematic body and the platformer character component.
		auto view = registry.view<
			core::Transform,
			physics::PhysicsBody,
			physics::BoxCollider,
			physics::kinematics::KinematicBody,
			PlatformerCharacter,
			PlatformerCharacterGround,
			PlatformerCharacterAir
		>(); 

		//iterate through each platformer character entity
		for (auto [entity, transform, body, collider, kin, character, ground, air] : view.each()) 
		{
			//acceleration and friction selection whether on ground or air
			float acceleration = character.grounded ? ground.acceleration : air.acceleration;
			float friction = character.grounded ? ground.friction : air.friction;

			//1. Movement & Friction
			//if there is a desired movement, calculate velocity
			if (character.move_x != 0.0f) 
			{
				character.velocity.x += character.move_x * acceleration * dt;
				character.velocity.x = std::clamp(character.velocity.x, -character.max_speed, character.max_speed);
			} 
			else 
			{
				//decelerate when no longer moving
				float decel = friction * dt;
				if (std::abs(character.velocity.x) <= decel) 
				{
					character.velocity.x = 0.0f;
				} 
				else 
				{
					character.velocity.x -= std::copysign(decel, character.velocity.x);
				}
			}

			// 2. Gravity & Jump
			if (!character.grounded) 
			{
				//calculate velcoity due to gravity after a change in time
				character.velocity.y += gravity * dt;
			}
			if (character.wants_jump && character.grounded) 
			{
				//set velocity of character to impulse upwards.
				//remove character ground state aswell
				character.velocity.y = -character.jump_impulse;
				character.grounded = false;
			}
			character.wants_jump = false;

			glm::vec3 next_pos = transform.position;

			// 3. Sweep X (walls)
			glm::vec3 move_x(character.velocity.x * dt, 0.0f, 0.0f);
			if (std::abs(move_x.x) > 1e-5f) 
			{
				auto hit_x = physics::sweep_box(
					collider.half_extents, next_pos, transform.rotation, move_x, body.jolt_body_id
				);

				if (hit_x.hit) 
				{
					next_pos.x += move_x.x * hit_x.fraction - std::copysign(skin_width, move_x.x);
					character.velocity.x = 0.0f;
				} 
				else 
				{
					next_pos.x += move_x.x;
				}
			}

			// 4. Sweep Y (floor / ceiling)
			glm::vec3 move_y(0.0f, character.velocity.y * dt, 0.0f);

			auto hit_y = physics::sweep_box(
				collider.half_extents, next_pos, transform.rotation, move_y, body.jolt_body_id
			);

			if (hit_y.hit) 
			{
				next_pos.y += move_y.y * hit_y.fraction - std::copysign(skin_width, move_y.y);
				// If we were moving down (positive Y) and hit a surface, we're grounded
				if (character.velocity.y > 0.0f) 
				{
					character.grounded = true;
				}
				character.velocity.y = 0.0f;
			} 
			else 
			{
				next_pos.y += move_y.y;

				// Do a tiny downward probe to stay grounded on flat floors
				auto ground_probe = physics::sweep_box(
					collider.half_extents, next_pos, transform.rotation, glm::vec3(0.0f, 2.0f, 0.0f), body.jolt_body_id
				);

				character.grounded = ground_probe.hit;
			}

			// 5. Hand the resolved destination to Jolt's kinematic body
			kin.target_position = next_pos;
			kin.target_rotation = transform.rotation;
		}
	}
}
