#include "Graphics/GLObject.h"

#include <GL/glew.h>

namespace SnackerEngine
{

	void GLObject::deleteObject()
	{
		if (id == 0) return;
		switch (type)
		{
		case Type::BUFFER: glDeleteBuffers(1, &id); break;
		case Type::VERTEX_ARRAY: glDeleteVertexArrays(1, &id); break;
		case Type::FRAME_BUFFER: glDeleteFramebuffers(1, &id); break;
		case Type::RENDER_BUFFER: glDeleteRenderbuffers(1, &id); break;
		case Type::PROGRAM: glDeleteProgram(id); break;
		case Type::TEXTURE: glDeleteTextures(1, &id); break;
		}
		id = 0;
	}

}