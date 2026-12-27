#pragma once

#include "Utility/Assertions.h"

namespace SnackerEngine
{
#ifndef NDEBUG
#define GLCall(x) GLClearErrors(); x; ASSERT(GLLogCall(#x, __FILE__, __LINE__))
#else
#define GLCall(x) x
#endif // NDEBUG
	//------------------------------------------------------------------------------------------------------
	/// Clears and prints all previous GL errors
	void GLClearErrors();
	//------------------------------------------------------------------------------------------------------
	/// Prints errors if there were any
	bool GLLogCall(const char* function, const char* file, int line);
	//------------------------------------------------------------------------------------------------------
}