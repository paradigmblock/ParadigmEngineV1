#pragma once
#include <SDL3/SDL.h>

namespace InputSystem
{
	void Update();
	
	bool IsKeyDown(SDL_Scancode key);

	float GetHorizontalAxis();
	float GetVerticalAxis();
}
