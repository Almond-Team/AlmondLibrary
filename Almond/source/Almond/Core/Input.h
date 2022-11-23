#pragma once

#include "Almond/Core/Codes/KeyCodes.h"
#include "Almond/Core/Codes/MouseCodes.h"

#include <glm/glm.hpp>

namespace Almond {

	class Input
	{
	public:
		static bool IsKeyPressed(KeyCode key);

		static bool IsMouseButtonPressed(MouseCode button);
		static glm::vec2 GetMousePosition();
		static float GetMouseX();
		static float GetMouseY();
	};
}