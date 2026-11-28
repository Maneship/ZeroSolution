#pragma once
#include "../../hooks/hooks.h"

namespace visuals
{
	using namespace ImGui;

	void render();
	void render_skeleton(c_base_entity* entity, float* color);
}