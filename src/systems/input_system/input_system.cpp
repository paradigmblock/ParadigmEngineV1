#include "./input_system.hpp"

namespace InputSystem
{
	static const bool* keyboardState = nullptr;
	
	void Update()
	{
		keyboardState = SDL_GetKeyboardState(nullptr);
	}

	bool IsKeyDown(SDL_Scancode key)
	{
		return keyboardState && keyboardState[key];
	}

	float GetHorizontalAxis()
	{
		float axis = 0.0f;
		if (IsKeyDown(SDL_SCANCODE_A) || IsKeyDown(SDL_SCANCODE_LEFT))  axis -= 1.0f;
		if (IsKeyDown(SDL_SCANCODE_D) || IsKeyDown(SDL_SCANCODE_RIGHT)) axis += 1.0f;
		return axis;
	}

	float GetVerticalAxis()
	{
		float axis = 0.0f;
		if (IsKeyDown(SDL_SCANCODE_W) || IsKeyDown(SDL_SCANCODE_UP))    axis -= 1.0f;
		if (IsKeyDown(SDL_SCANCODE_S) || IsKeyDown(SDL_SCANCODE_DOWN))  axis += 1.0f;
		return axis;
	}
}

