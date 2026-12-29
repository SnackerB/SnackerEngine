#include "Graphics/Window.h"
#include "Core/Log.h"

#include <GLFW/glfw3.h>
#include <unordered_map>

namespace SnackerEngine
{

	/// All cursors that were used so far. Each shape is only created once
	static std::unordered_map<Window::CursorShape, GLFWcursor*> cursors;

	bool Window::onUpdateWindowSize(GLFWwindow* window, int width, int height)
	{
		// If the window is minimized, do nothing (would otherwise report (0, 0) as window size)
		if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return false;
		size = Vec2i(width, height);
		return true;
	}

	/// Helper function that clips the given size to the native screen dimensions.
	static void clipToScreenDims(Vec2i& size) {
		Vec2i screenDims = Window::getNativeScreenDimensions();
		if (size.x > screenDims.x)
			size.x = screenDims.x;
		if (size.y > screenDims.y)
			size.y = screenDims.y;
	}

	bool Window::initialize(Vec2i size, const std::string& name)
	{
		// Print errors reported by GLFW
		glfwSetErrorCallback(
			[](int code, const char* description)
			{
				errorLogger << LOGGER::BEGIN << "GLFW error " << code << ": " << description << LOGGER::ENDL;
			}
		);
		// Initialize the library 
		if (!glfwInit())
		{
			errorLogger << LOGGER::BEGIN << "GLFW could not be initialized!" << LOGGER::ENDL;
			return false;
		}
		// Required OpenGL version
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
		// Multisampling Antialiasing
		glfwWindowHint(GLFW_SAMPLES, 4);
#ifndef NDEBUG
		// Let OpenGL report errors itself
		glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif // NDEBUG
		// Clip window to native screen dimensions if it is too large
		Window::size = size;
		clipToScreenDims(Window::size);
		// Create window!
		activeWindow = glfwCreateWindow(Window::size.x, Window::size.y, name.c_str(), nullptr, nullptr);
		// Check if window was created successfully
		if (!activeWindow)
		{
			errorLogger << LOGGER::BEGIN << "Window could not be created!" << LOGGER::ENDL;
			glfwTerminate();
			return false;
		}
		// The window might be smaller than requested
		glfwGetWindowSize(activeWindow, &Window::size.x, &Window::size.y);
		// Window was successfully created!
		return true;
	}

	void Window::terminate()
	{
		glfwTerminate(); 
		cursors.clear(); 
		activeWindow = nullptr;
	}

	Vec2i Window::getPosition()
	{
		Vec2i result{};
		glfwGetWindowPos(activeWindow, &result.x, &result.y);
		return result;
	}

	Vec2d Window::getMousePosition()
	{
		Vec2d position{};
		glfwGetCursorPos(activeWindow, &position.x, &position.y);
		return position;
	}

	bool Window::shouldClose()
	{
		return glfwWindowShouldClose(activeWindow);
	}

	bool Window::isMinimized()
	{
		return glfwGetWindowAttrib(activeWindow, GLFW_ICONIFIED);
	}

	void Window::setSize(Vec2i size)
	{
		// Clip window to native screen dimensions if it is too large
		clipToScreenDims(size);
		glfwSetWindowSize(activeWindow, size.x, size.y);
		// Note: We don't set Window::size variable, since this resize will trigger the resize callback anyways.
	}

	/// Helper function for setPosition() that determines if the given window is visible on any monitor
	static bool isOnAnyMonitor(Vec2i position, Vec2i size)
	{
		int monitorCount = 0;
		GLFWmonitor** monitors = glfwGetMonitors(&monitorCount);
		for (int i = 0; i < monitorCount; ++i) {
			int x, y, width, height;
			glfwGetMonitorWorkarea(monitors[i], &x, &y, &width, &height);
			if (position.x < x + width && position.x + size.x > x && position.y >= y && position.y < y + height) return true;
		}
		return false;
	}

	void Window::setPosition(Vec2i position)
	{
		if (!isOnAnyMonitor(position, size)) return;
		glfwSetWindowPos(activeWindow, position.x, position.y);
	}

	Vec2i Window::getNativeScreenDimensions()
	{
		const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
		return Vec2i(mode->width, mode->height);
	}

	Vec2<unsigned int> Window::getDPI()
	{
		float scaleX = 1.0f, scaleY = 1.0f;
		glfwGetWindowContentScale(activeWindow, &scaleX, &scaleY);
		return Vec2<unsigned int>(static_cast<unsigned int>(scaleX * 96.0f), static_cast<unsigned int>(scaleY * 96.0f));
	}

	void Window::hideCursor()
	{
		glfwSetInputMode(activeWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	}

	void Window::showCursor()
	{
		glfwSetInputMode(activeWindow, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	}

	/// Helper function that creates a new cursor of the given shape
	static GLFWcursor* createCursor(Window::CursorShape cursorShape)
	{
		switch (cursorShape)
		{
		case Window::CursorShape::ARROW: return glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
		case Window::CursorShape::IBEAM: return glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
		case Window::CursorShape::CROSSHAIR: return glfwCreateStandardCursor(GLFW_CROSSHAIR_CURSOR);
		case Window::CursorShape::HAND: return glfwCreateStandardCursor(GLFW_HAND_CURSOR);
		case Window::CursorShape::HRESIZE: return glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
		case Window::CursorShape::VRESIZE: return glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
		default: return nullptr; // The default cursor of the system
		}
	}

	void Window::setCursorShape(CursorShape cursorShape)
	{
		auto it = cursors.find(cursorShape);
		// Only create the cursor if it's used for the first time
		if (it == cursors.end()) it = cursors.emplace(cursorShape, createCursor(cursorShape)).first;
		glfwSetCursor(activeWindow, it->second);
	}

}