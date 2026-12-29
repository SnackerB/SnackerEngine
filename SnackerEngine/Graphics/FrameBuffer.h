#pragma once

#include "Graphics/GLObject.h"
#include "Math/Vec.h"
#include "Graphics/Texture.h"

namespace SnackerEngine
{

	/// Frame buffers can be used as render targets, in which case everything is rendered to a texture.
	/// This texture can later be read from.
	class FrameBuffer
	{
	private:
		/// The frame buffer itself. Only refers to the texture and the render buffer
		GLObject glObjectFrameBuffer{ GLObject::Type::FRAME_BUFFER, 0 };
		/// Memory for depth and stencil values. Only exists if one of the two tests is turned on
		GLObject glObjectRenderBuffer{ GLObject::Type::RENDER_BUFFER, 0 };
		Vec2i dimensions{};
		Texture texture{}; // TODO: Support multiple textures (e.g. for deferred shading).
		bool doDepthTesting{ true };
		bool doStencilTesting{ false };
	public:
		/// Default Constructor
		FrameBuffer() = default;
		/// Constructor specifying if depth and stencil testing are done
		explicit FrameBuffer(const bool& doDepthTesting = true, const bool& doStencilTesting = false)
			: doDepthTesting(doDepthTesting), doStencilTesting(doStencilTesting) {}
		/// Setters. Should only be used before calling finalize().
		void setDoDepthTesting(bool doDepthTesting);
		void setDoStencilTesting(bool doStencilTesting);
		void attachTexture(const Texture& texture);
		/// Call this function after setting up all flags and textures
		void finalize();

		//==================================================================================================
		/// The following functions should only be used after finalizing the framebuffer.
		//==================================================================================================
		
		/// Binds the frameBuffer as active render target
		void bindAsTarget();
		/// Unbinds all frameBuffers, rendering is done to the default frameBuffer
		static void unbindAllTargets();
		/// Binds the FrameBuffer texture to the given slot
		void bindTexture(const unsigned int& slot = 0);
		/// Returns the FrameBuffer texture
		const Texture& getTexture() const { return texture; }
		/// Replaces the texture, for example with one of a different size
		void replaceTexture(const Texture& texture);
	};

}