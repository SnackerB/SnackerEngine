#include "Graphics/FrameBuffer.h"
#include "Core/Log.h"
#include "Core/Assert.h"
#include "AssetManager/TextureManager.h"
#include "Graphics/Renderer.h"
#include "Graphics/Window.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>

namespace SnackerEngine
{
	void FrameBuffer::setDoDepthTesting(bool doDepthTesting)
	{
#ifndef NDEBUG
		if (glObjectFrameBuffer.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Can't change framebuffer options when already initialized." << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		this->doDepthTesting = doDepthTesting;
	}

	void FrameBuffer::setDoStencilTesting(bool doStencilTesting)
	{
#ifndef NDEBUG
		if (glObjectFrameBuffer.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Can't change framebuffer options when already initialized." << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		this->doStencilTesting = doStencilTesting;
	}

	void FrameBuffer::attachTexture(const Texture& texture)
	{
#ifndef NDEBUG
		if (glObjectFrameBuffer.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Can't change framebuffer options when already initialized." << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		this->texture = texture;
		this->dimensions = texture.getSize();
	}

	void FrameBuffer::finalize()
	{
#ifndef NDEBUG
		if (glObjectFrameBuffer.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Can't finalize framebuffer when already initialized." << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		if (!texture.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Textures have to be initialized before using with a framebuffer." << LOGGER::ENDL;
			return;
		}
		if (TextureManager::getTextureData(texture).textureType == Texture::TextureType::CUBEMAP) {
			// TODO: Support cubemaps. Each side has to be attached and drawn separately
			warningLogger << LOGGER::BEGIN << "Framebuffers don't support cubemaps yet." << LOGGER::ENDL;
			return;
		}
		// First, generate the frame buffer
		unsigned int id = 0;
		glGenFramebuffers(1, &id);
		glObjectFrameBuffer = GLObject(GLObject::Type::FRAME_BUFFER, id);
		// bind it
		glBindFramebuffer(GL_FRAMEBUFFER, glObjectFrameBuffer.getID());
		//Create RenderBuffer Object for Depth and/or Stencil Testing
		if (doDepthTesting || doStencilTesting)
		{
			id = 0;
			glGenRenderbuffers(1, &id);
			glObjectRenderBuffer = GLObject(GLObject::Type::RENDER_BUFFER, id);
			glBindRenderbuffer(GL_RENDERBUFFER, glObjectRenderBuffer.getID());
			if (doDepthTesting && !doStencilTesting)
			{
				glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, dimensions.x, dimensions.y);
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, glObjectRenderBuffer.getID());
			}
			else if (doDepthTesting && doStencilTesting)
			{
				glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, dimensions.x, dimensions.y);
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, glObjectRenderBuffer.getID());
			}
			else if (!doDepthTesting && doStencilTesting)
			{
				glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, dimensions.x, dimensions.y);
				glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, glObjectRenderBuffer.getID());
			}
		}
		// Bind texture
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, TextureManager::getTextureData(texture).GPU_ID, 0);
		// Check status
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			warningLogger << LOGGER::BEGIN << "Framebuffer is not complete." << LOGGER::ENDL;
			// Delete the glObjects again, so that this FrameBuffer doesn't count as initialized
			glObjectFrameBuffer = GLObject();
			glObjectRenderBuffer = GLObject();
		}
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
#ifdef _DEBUG
		glBindRenderbuffer(GL_RENDERBUFFER, 0);
#endif // _DEBUG
	}

	void FrameBuffer::bindAsTarget()
	{
#ifndef NDEBUG
		if (!glObjectFrameBuffer.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Can't use framebuffer when not initialized." << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		glBindFramebuffer(GL_FRAMEBUFFER, glObjectFrameBuffer.getID());
		glBindRenderbuffer(GL_RENDERBUFFER, glObjectRenderBuffer.getID());
		Renderer::changeViewPort(dimensions);
	}

	void FrameBuffer::unbindAllTargets()
	{
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glBindRenderbuffer(GL_RENDERBUFFER, 0);
		Renderer::changeViewPort(Window::getSize());
	}

	void FrameBuffer::bindTexture(const unsigned int& slot)
	{
#ifndef NDEBUG
		if (!glObjectFrameBuffer.isValid())
		{
			warningLogger << LOGGER::BEGIN << "Tried to bind texture to uninitialized framebuffer." << LOGGER::ENDL;
			return;
		}
#endif // NDEBUG
		texture.bind(slot);
	}

	void FrameBuffer::replaceTexture(const Texture& texture)
	{
		// Delete the old frame buffer and render buffer
		glObjectFrameBuffer = GLObject();
		glObjectRenderBuffer = GLObject();
		// And generate new ones
		attachTexture(texture);
		finalize();
	}

}