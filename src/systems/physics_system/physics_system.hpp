#ifndef PHYSICS_SYSTEM_HPP
#define PHYSICS_SYSTEM_HPP

namespace PhysicsSystem
{
	struct TransformComponent
	{
		glm::vec3 position{0.0f};
		glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f}
	};
}

#endif //PHYSICS_SYSTEM_HPP
