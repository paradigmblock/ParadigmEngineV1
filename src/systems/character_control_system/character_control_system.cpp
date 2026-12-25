#ifndef CHARACTER_CONTROL_SYSTEM_CPP
#define CHARACTER_CONTROL_SYSTEM_CPP
#include "./character_control_system.hpp"

void CharacterControlSystem::Update(entt::registry& registry, float dt)
{
	auto view = registry.view<CharacterControllerComponent>();
}

#endif
