#pragma once

#include "Graphics/Mesh.h"

namespace SnackerEngine
{

	std::vector<Mesh> loadModelOBJ(const std::string& path, const bool& printDebug = false);

}