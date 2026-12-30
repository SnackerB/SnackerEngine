#pragma once

#include "Graphics/Mesh.h"

#include <string>

namespace SnackerEngine
{

	std::vector<Mesh> loadModelOBJ(const std::string& path, const bool& printDebug = false);

}