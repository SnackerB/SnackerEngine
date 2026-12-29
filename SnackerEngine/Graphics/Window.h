#pragma once

#include "Math/Vec.h"
#include <string>

/// Forward declaration of GLFWindow struct
struct GLFWwindow;

namespace SnackerEngine
{

	/// Class for creating and managing the window.
	/// Note that it is a fully static class that cannot be constructed
	class Window
	{
		/// Engine and Renderer need to access the active window
		friend class Engine;
		friend class Renderer;
		/// The current window size
		inline static Vec2i size{};
		/// Pointer to the active GLFWwindow
		inline static GLFWwindow* activeWindow = nullptr;
		/// Helper function that sets the window size. Is called by the window resize callback in Engine.
		/// Returns false when the window is minimized, and otherwise true.
		static bool onUpdateWindowSize(GLFWwindow* window, int width, int height);
		/// Creates and initializes the window. Also initializes GLFW. Returns true on success and false
		/// if something went wrong. Called by Engine::initialize.
		static bool initialize(Vec2i size, const std::string& name);
		/// Destroys the window. Also terminates GLFW. Called by Engine::terminate.
		static void terminate();
	public:
		/// Deleted constructor: this is a purely static class!
		Window() = delete;
		/// Getters
		static Vec2i getSize() { return size; };
		static Vec2i getPosition();
		static Vec2d getMousePosition();
		static bool shouldClose();
		static bool isMinimized();
		/// Setters
		static void setSize(Vec2i size);
		static void setPosition(Vec2i position);
		/// Returns the screen dimensions of the primary monitor.
		static Vec2i getNativeScreenDimensions();
		/// Returns the x and y dpi of the monitor the engine is run on
		static Vec2<unsigned int> getDPI();
		/// Hides the cursor
		static void hideCursor();
		/// Shows the cursor again
		static void showCursor();
		/// Enum for different cursor shapes
		enum class CursorShape {
			DEFAULT,
			ARROW,
			IBEAM,
			CROSSHAIR,
			HAND,
			HRESIZE,
			VRESIZE,
		};
		/// Sets the cursor to the given shape
		static void setCursorShape(CursorShape cursorShape);
	};

}