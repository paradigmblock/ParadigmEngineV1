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
#include "./systems/paradigm/camera/camera.hpp"
#include "./systems/paradigm/rendering_3d/rendering_3d.hpp"
#include "./systems/paradigm/infantry_character/infantry_character.hpp"

int main(int argc, char **argv)
{
	//-------INITIALIZE SDL3-----------
	if(!SDL_Init(SDL_INIT_VIDEO)) {
		SDL_Log("SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}
	
	//-------INITIALIZE WINDOW---------
	SDL_Window *window = nullptr;
	if(!(window = SDL_CreateWindow("ParadigmEngine", 1920, 1080, 0))) {
		SDL_Log("SDL_CreateWindow Failed %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	
	//set to relative mouse mode
	SDL_SetWindowRelativeMouseMode(window, true);

	if(!paradigm::rendering_3d::init(window))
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

	//======================================================
	//----------------------PLAYER--------------------------
	//======================================================
	entt::entity player = registry.create();
	registry.emplace<paradigm::core::Transform>(
		player, 
		glm::vec3{100.0f, 10000.0f, 0.0f},     // position
		glm::quat{1.0f, 0.0f, 0.0f, 0.0f} // rotation (identity)
	);
	registry.emplace<paradigm::physics::PhysicsBody>(
		player, //entity
		0xFFFFFFFF, //jolt handle will be set by physics system
		0.0f,  //friction
		0.0f //restitution
	);
	registry.emplace<paradigm::physics::BoxCollider>(
		player,
		glm::vec3{16.0f, 32.0f, 16.0f}
	);
	registry.emplace<paradigm::physics::kinematics::KinematicBody>(
		player,
		glm::vec3{100.0f, 10000.0f, 0.0f},    // target_position (matches spawn)
		glm::quat{1.0f, 0.0f, 0.0f, 0.0f}   // target_rotation
	);
	registry.emplace<paradigm::infantry_character::InfantryCharacter>(
		player,
		0.0f,
		0.0f,
		20.0f
	);

	const int floors = 4;
	glm::vec3 floor_positions[] = {
		glm::vec3{400.0f, 500.0f, 0.0f},
		glm::vec3{100.0f, 200.0f, 0.0f},
		glm::vec3{600.0f, 400.0f, 0.0f},
		glm::vec3{450.0f, 300.0f, 0.0f}
	};

	//======================================================
	//----------------------FLOORS--------------------------
	//======================================================
	for(int i = 0; i < floors; i++)
	{
		const float floor_w = 200.0f;
		const float floor_h = 40.0f;
		const float floor_depth = 170.0f;
		entt::entity floor = registry.create();

		registry.emplace<paradigm::core::Transform>(
			floor,
			floor_positions[i],
			glm::quat{1.0f, 0.0f, 0.0f, 0.0f}
		);
		registry.emplace<paradigm::physics::PhysicsBody>(
									  floor,
			0xFFFFFFFF,
			0.0f,
			0.0f
		);
		registry.emplace<paradigm::physics::BoxCollider>(
			floor,
			glm::vec3{floor_w * 0.5f, floor_h * 0.5f, floor_depth * 0.5f}
		);
	}


	//======================================================
	//----------------------CAMERA--------------------------
	//======================================================
	entt::entity camera = registry.create();
	registry.emplace<paradigm::core::Transform>(
		camera, 
		glm::vec3{350.0f, 350.0f, 700.0f}
	);
	registry.emplace<paradigm::camera::Camera>(
		camera,
		100.0f,
		0.1f,
		1000.0f
	);

	auto& cam_transform = registry.get<paradigm::core::Transform>(camera);
	auto& cam = registry.get<paradigm::camera::Camera>(camera);

	int win_w = 0, win_h = 0;
	SDL_GetWindowSize(window, &win_w, &win_h);
	float aspect = static_cast<float>(win_w) / static_cast<float>(win_h);
	glm::mat4 projection = paradigm::camera::get_projection_matrix(cam, aspect);



	paradigm::physics::rigid_body::init_bodies(registry);
	paradigm::physics::kinematics::init_bodies(registry);
	paradigm::physics::init_static_bodies(registry);
	paradigm::physics::optimize_broad_phase();

	const float fixed_dt = 1.0f / 60.0f;
	float accumulator = 0.0f;
		

	//======================================================
	//------------------MAIN LOOP---------------------------
	//======================================================
	while(running) //main game loop
	{
		float mouse_dx = 0.0f;
		float mouse_dy = 0.0f;
		//-------POLL-EVENTS------//
		while(SDL_PollEvent(&event))
		{
			if(event.type == SDL_EVENT_QUIT)
				running = false;
			if(event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
				running = false;
			if(event.type == SDL_EVENT_MOUSE_MOTION)
			{
				mouse_dx += event.motion.xrel;
				mouse_dy -= event.motion.yrel;
			}
		}

		Uint64 currentTime = SDL_GetTicksNS();
		float dt = (float)(currentTime - lastTime) / (double)SDL_NS_PER_SECOND;
		if(dt > 0.05f) dt = 0.05f;
		lastTime = currentTime;

		accumulator += dt;
		while(accumulator >= fixed_dt)
		{
			paradigm::infantry_character::update(registry, fixed_dt, mouse_dx, mouse_dy);
			mouse_dx = 0.0f;
			mouse_dy = 0.0f;
			paradigm::physics::rigid_body::sync_in(registry);
			paradigm::physics::kinematics::sync_in(registry, fixed_dt);
			paradigm::physics::step(fixed_dt);
			paradigm::physics::rigid_body::sync_out(registry);
			paradigm::physics::kinematics::sync_out(registry);
			accumulator -= fixed_dt;
		}

		paradigm::infantry_character::sync_camera(registry, player, camera);
		glm::mat4 view_matrix = paradigm::camera::get_view_matrix(cam_transform.position, cam_transform.rotation);
		paradigm::rendering_3d::update(registry, view_matrix, projection);

		SDL_Delay(1000 / 60);
	}

	paradigm::physics::shutdown();
	paradigm::rendering_3d::shutdown();
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
