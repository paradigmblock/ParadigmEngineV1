//main.cpp
#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

#include "./systems/paradigm/rendering_2d/rendering_2d.hpp"
#include "./systems/paradigm/physics/collision/collision.hpp"
#include "./systems/paradigm/physics/kinematics/kinematics.hpp"
#include "./systems/paradigm/physics/rigid_body/rigid_body.hpp"
#include "./systems/paradigm/core/core.hpp"
#include "./systems/paradigm/physics/physics.hpp"
#include "./systems/paradigm/platformer_character/platformer_character.hpp"

int main(int argc, char **argv)
{
	//=========INITIALIZE SDL3==============
	if(!SDL_Init(SDL_INIT_VIDEO)) {
		SDL_Log("SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	
	//=========INITIALIZE WINDOW============
	SDL_Window *window = nullptr;

	if(!(window = SDL_CreateWindow("ParadigmEngine", 800, 600, 0))) {
		SDL_Log("SDL_CreateWindow Failed %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}

	//=========INITIALIZE RENDERER==========
	SDL_Renderer* renderer = nullptr;

	if(!(renderer = SDL_CreateRenderer(window, nullptr)))
	{
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	bool running = true;
	Uint64 lastTime = SDL_GetTicksNS();
	
	SDL_Event event;

	//=========ENTITY CREATION==============
	
	entt::registry registry;

	paradigm::physics::init();

	entt::entity player = registry.create();
	registry.emplace<paradigm::core::Transform>(
		player, 
		glm::vec3{100.0f, 100.0f, 0.0f},     // position
		glm::quat{1.0f, 0.0f, 0.0f, 0.0f} // rotation (identity)
	);
	registry.emplace<paradigm::physics::PhysicsBody>(
		player, //entity
		0, //jolt handle will be set by system
		MotionType::Dynamic,
		10,  //friction
		0 //restitution
	);
	registry.emplace<paradigm::physics::rigid_body::RigidBody>(
		player,
		10, //mass
		glm::vec3{0.0f}, //linear velocity
		glm::vec3{0.0f}, //pending_force
		glm::vec3{0.0f}, //pending_impulse
	);
	registry.emplace<paradigm::platformer_character::PlatformerCharacter>(
		player,
		0.0f, //move_x
		false, //want to jump
		200.0f, //max speed
		1500.0f, //accel
		1000.0f, //friction
		300.0f, //jump_impulse
		false //grounded
	);
	registry.emplace<paradigm::rendering_2d::Draw>(
		player,
		glm::vec3{32.0f, 32.0f, 0.0f}, size
		SDL_Color{255,255,255,255}
	);



	const float floor_w = 800.0f;
	const float floor_h = 40.0f;
	entt::entity floor = registry.create();

	paradigm::core::Transform& floor_transform = registry.emplace<paradigm::core::Transform>(floor);
	floor_transform.position = {400.0f, 500.0f, 0.0f};
	registry.emplace<paradigm::physics::PhysicsBody>(
		floor
	);

	paradigm::physics::rigid_body::RigidBody& floor_rb = registry.emplace<paradigm::physics::rigid_body::RigidBody>(floor);
	floor_rb.is_static = true;
	floor_rb.friction = 0.0f;

	registry.emplace<paradigm::rendering_2d::Draw>(
		floor,
		glm::vec3{floor_w, floor_h, 0.0f},
		SDL_Color{255,255,255,255}
	);

	paradigm::physics::optimize_broad_phase();


	while(running) //main game loop
	{
		while(SDL_PollEvent(&event))
		{
			if(event.type == SDL_EVENT_QUIT)
				running = false;
			if(event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
				running = false;
		}

		Uint64 currentTime = SDL_GetTicksNS();
		float dt = (float)(currentTime - lastTime) / (double)SDL_NS_PER_SECOND;
		if(dt > 0.05f) dt = 0.05f;
		lastTime = currentTime;
		
		SDL_SetRenderDrawColor(renderer, 20, 20, 25, 255);
		SDL_RenderClear(renderer);


		//TEMP INPUT
		const bool* keys = SDL_GetKeyboardState(nullptr);

		auto view = registry.view<paradigm::platformer_character::PlatformerCharacter>();
		for (auto [entity, character] : view.each()) {
		    character.move_x = 0.0f;
		    if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  character.move_x -= 1.0f;
		    if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) character.move_x += 1.0f;

		    if (keys[SDL_SCANCODE_SPACE]) {
			character.wants_jump = true;
		    }
		}

		paradigm::platformer_character::update(registry, dt);
		paradigm::physics::step(registry, dt);

		//DEBUG
		paradigm::core::Transform& transform = registry.get<paradigm::core::Transform>(player);
		SDL_Log("Position: (%6.2f, %6.2f, %6.2f)", transform.position.x, transform.position.y, transform.position.z);
		
		paradigm::rendering_2d::update(registry, renderer);

		SDL_RenderPresent(renderer);

		SDL_Delay(1000 / 60);
	}

	paradigm::physics::shutdown();
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
