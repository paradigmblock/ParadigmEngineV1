#include <iostream>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

//#include "./systems/input_system/input_system.hpp"
//#include "./systems/platformer_character_system/platformer_character_system.hpp"
//#include "./systems/render_2d_system/render_2d_system.hpp"
#include "./systems/paradigm/physics/collision/collision.hpp"
#include "./systems/paradigm/physics/kinematics/kinematics.hpp"
#include "./systems/paradigm/physics/rigid_body/rigid_body.hpp"
#include "./systems/paradigm/core/core.hpp"
#include "./systems/paradigm/physics/physics.hpp"


int main(int argc, char **argv)
{
	if(!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_Log("SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	SDL_Window *window = nullptr;

	if(!(window = SDL_CreateWindow("ParadigmEngine", 800, 600, 0)))
	{
		SDL_Log("SDL_CreateWindow Failed %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}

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

	entt::registry registry;

	paradigm::physics::init();

	auto box = registry.create();
	registry.emplace<paradigm::core::Transform>(
		box, 
		glm::vec3{0.0f, 10.0f, 0.0f},     // position
		glm::quat{1.0f, 0.0f, 0.0f, 0.0f} // rotation (identity)
	);
	registry.emplace<paradigm::physics::rigid_body::RigidBody>(box);
	paradigm::physics::create_body(registry, box);

	//registry.emplace<PlatformerCharacterSystem::ControlPlatformerCharacterComponent>(
		//player,
		//glm::vec3{0.0f, 0.0f, 0.0f}, //wishDirection
		//64.0f*70.0f, //movementAcceleration
		//64.0f * 400.0f, //maxSpeed
		//64.0f * 1000.0f, //maxAcceleration
		//10.0f //coeffFriction
	//);

	//registry.emplace<Render2DSystem::DrawBoxComponent>(
		//player,
		//glm::vec3{32.0f, 32.0f, 0.0f},
		//SDL_Color{255,255,255,255}
	//);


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
		float delta_seconds = (float)(currentTime - lastTime) / (double)SDL_NS_PER_SECOND;
		lastTime = currentTime;
		
		SDL_SetRenderDrawColor(renderer, 20, 20, 25, 255);
		SDL_RenderClear(renderer);

		paradigm::physics::step(registry, 1.0f / 60.0f);

		auto& tf = registry.get<paradigm::core::Transform>(box);
		std::cout << "Box Y: " << tf.position.y << '\n';
		
		SDL_Delay(1000 / 60);

		SDL_RenderPresent(renderer);
	}

	paradigm::physics::shutdown();
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
