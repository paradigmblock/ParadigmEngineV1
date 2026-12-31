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
		glm::vec3{100.0f, 100.0f, 0.0f},     // position
		glm::quat{1.0f, 0.0f, 0.0f, 0.0f} // rotation (identity)
	);
	registry.emplace<paradigm::physics::PhysicsBody>(
		player, //entity
		0xFFFFFFFF, //jolt handle will be set by physics system
		0.5f,  //friction
		0.0f //restitution
	);
	registry.emplace<paradigm::physics::BoxCollider>(
		player,
		glm::vec3{16.0f, 16.0f, 16.0f}
	);
	registry.emplace<paradigm::physics::kinematics::KinematicBody>(
		player,
		glm::vec3{100.0f, 100.0f, 0.0f},    // target_position (matches spawn)
		glm::quat{1.0f, 0.0f, 0.0f, 0.0f}   // target_rotation
	);
	registry.emplace<paradigm::platformer_character::PlatformerCharacter>(
		player,
		0.0f, //move_x
		false, //want to jump
		500.0f, //max speed
		600.0f, //jump_impulse
		false, //grounded
		1400.0f
	);
	registry.emplace<paradigm::platformer_character::PlatformerCharacterGround>(
		player,
		2000.0f, //acceleration
		25000.0f //friction
	);
	registry.emplace<paradigm::platformer_character::PlatformerCharacterAir>(
		player,
		2000.0f, //acceleration 
		1000.0f //friction
	);

	const int floors = 4;
	glm::vec3 floor_positions[] = {
		glm::vec3{400.0f, 500.0f, 0.0f},
		glm::vec3{100.0f, 200.0f, 0.0f},
		glm::vec3{600.0f, 400.0f, 0.0f},
		glm::vec3{450.0f, 300.0f, 0.0f}
	};

	//======================================================
	//----------------------FLOOR---------------------------
	//======================================================
	for(int i = 0; i < floors; i++)
	{
		const float floor_w = 150.0f;
		const float floor_h = 25.0f;
		const float floor_depth = 25.0f;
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
	registry.emplace<paradigm::core::Transform>(camera, glm::vec3{350.0f, 350.0f, 700.0f});
	registry.emplace<paradigm::camera::Camera>(camera);

	auto& cam_transform = registry.get<paradigm::core::Transform>(camera);
	auto& cam = registry.get<paradigm::camera::Camera>(camera);
	const auto& player_pos = registry.get<paradigm::core::Transform>(player).position;

	int width, height;
	SDL_GetWindowSize(window, &width, &height);

	cam.projection = glm::perspective(
		glm::radians(cam.fov),
		static_cast<float>(width) / static_cast<float>(height),
		cam.near_plane,
		cam.far_plane
	);
	cam.projection[1][1] *= -1.0f;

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
		//-------POLL-EVENTS------//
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

		accumulator += dt;
		while(accumulator >= fixed_dt)
		{
			paradigm::platformer_character::update(registry, fixed_dt);
			paradigm::physics::rigid_body::sync_in(registry);
			paradigm::physics::kinematics::sync_in(registry, fixed_dt);
			paradigm::physics::step(fixed_dt);
			paradigm::physics::rigid_body::sync_out(registry);
			paradigm::physics::kinematics::sync_out(registry);
			accumulator -= fixed_dt;
		}

		cam.view = glm::lookAt(
			cam_transform.position,
			player_pos,
			glm::vec3{0.0f, 1.0f, 0.0f}
		);
		paradigm::rendering_3d::update(registry, cam.view, cam.projection);

		SDL_Delay(1000 / 60);
	}

	paradigm::physics::shutdown();
	paradigm::rendering_3d::shutdown();
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
