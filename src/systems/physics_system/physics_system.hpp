#ifndef PHYSICS_SYSTEM_HPP
#define PHYSICS_SYSTEM_HPP
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace PhysicsSystem
{
	struct TransformComponent
	{
		glm::vec3 position{0.0f};
		glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
		glm::vec3 velocity{0.0f, 0.0f, 0.0f};
		glm::vec3 acceleration{0.0f, 0.0f, 0.0f};
	};

	void Update(entt::registry& registry, float dt);
}

#endif //PHYSICS_SYSTEM_HPP
