#ifndef CHARACTER_CONTROL_SYSTEM_HPP
#define CHARACTER_CONTROL_SYSTEM_HPP
#include <glm/glm.hpp>
#include <entt/entt.hpp>

namespace CharacterControlSystem
{
	struct CharacterControllerComponent
	{
		glm::vec3 wishDirection;
	};

	void Update(entt::registry& registry, float dt);
}

#endif
