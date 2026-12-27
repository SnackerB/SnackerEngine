#include "Engine.h"
#include "AssetManager/AssetManager.h"
#include "Graphics/Renderer.h"
#include "Core/Log.h"
#include "Utility\Timer.h"
#include "Core/Assert.h"
#include "Gui/GuiManager.h"
#include "Utility\Random.h"

#include <filesystem>
#include <shellscalingapi.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <thread>
#ifdef _WIN32
#include <Windows.h>
#endif

namespace SnackerEngine
{
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackKeyboard(GLFWwindow* window, int key, int scancode, int action, int mods)
	{
		if (activeScene)
		{
			activeScene->callbackKeyboard(key, scancode, action, mods);
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackMouseButton(GLFWwindow* window, int button, int action, int mods)
	{
		if (activeScene)
		{
			activeScene->callbackMouseButton(button, action, mods);
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackMouseMotion(GLFWwindow* window, double xpos, double ypos)
	{
		if (activeScene)
		{
			activeScene->callbackMouseMotion(Vec2d(xpos, ypos));
		}
		Vec2i screenDims = Renderer::getScreenDimensions();
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackWindowResize(GLFWwindow* window, int width, int height)
	{
		// If the window is minimized, do nothing (would otherwise report (0, 0) as window size)
		if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return;
		onUpdateWindowSize(Vec2i(width, height));
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackWindowPos(GLFWwindow* window, int posX, int posY)
	{
		// If the window is minimized, do nothing (would otherwise report (-32000, -32000) as window position)
		if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) return;
		if (activeScene)
		{
			activeScene->callbackWindowPosition(Vec2i(posX, posY));
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackMouseScroll(GLFWwindow* window, double xoffset, double yoffset)
	{
		if (activeScene)
		{
			activeScene->callbackMouseScroll(Vec2d(xoffset, yoffset));
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::callbackCharacterInput(GLFWwindow* window, unsigned int codepoint)
	{
		if (activeScene)
		{
			activeScene->callbackCharacterInput(codepoint);
		}
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::onUpdateWindowSize(Vec2i windowSize)
	{
		Renderer::screenDims = windowSize;
		Renderer::changeViewPort(Renderer::screenDims);
		if (activeScene)
		{
			activeScene->callbackWindowResize(windowSize);
		}
	}
	//------------------------------------------------------------------------------------------------------
	/// Helper function that adds a trailing slash to the end of a path
	static std::string addTrailingSlash(std::string path)
	{
		if (!path.empty() && path.back() != '/' && path.back() != '\\') path += '/';
		return path;
	}

	bool Engine::determineResourcePath(const std::string& resourceFolderPath)
	{
		std::vector<std::string> candidates = {
		"resources/",
		"../resources/",
		"../../resources/",
		"../SnackerEngine/resources/",
		"../../SnackerEngine/resources/",
		"../../../SnackerEngine/resources/",
		"../../../SnackerEngine/SnackerEngine/resources/",
		};
		if (!resourceFolderPath.empty()) candidates.insert(candidates.begin(), resourceFolderPath);
		// First check relative to the working directory, then relative to the executable
		std::filesystem::path basePathWorkingDir = std::filesystem::path{};
		std::filesystem::path basePathExecutable;
#ifdef _WIN32
		wchar_t path[MAX_PATH]{};
		GetModuleFileNameW(nullptr, path, MAX_PATH);
		basePathExecutable = std::filesystem::path(path).parent_path();
#else
		basePathExecutable = std::filesystem::read_symlink("/proc/self/exe").parent_path();
#endif
		for (const std::filesystem::path& basePath : { basePathWorkingDir, basePathExecutable })
		{
			for (const std::string& candidate : candidates) {
				const std::filesystem::path path = basePath / candidate;
				if (!std::filesystem::is_directory(path)) continue;
				if (!resourceFolderPath.empty() && candidate != resourceFolderPath)
					warningLogger << LOGGER::BEGIN << "Could not find resource folder \"" << resourceFolderPath << "\"." << LOGGER::ENDL;
				// Convert path to string and add trailing slash
				resourcePaths = { addTrailingSlash(path.string())};
				infoLogger << LOGGER::BEGIN << "Resource path: \"" << resourcePaths.front() << "\"" << LOGGER::ENDL;
				return true;
			}
		}
		errorLogger << LOGGER::BEGIN << "Could not find resource folder!" << LOGGER::ENDL;
		return false;
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::initialize(const int& windowWidth, const int& windowHeight, const std::string& windowName, const std::string& resourceFolderPath)
	{
		// Search for resource path
		if (!determineResourcePath(resourceFolderPath))
			return false;
		// Initialize Renderer class and create window
		if (!Renderer::initialize(windowWidth, windowHeight, windowName))
			return false;
		// Enable VSync by default
		setVSync(isEnabledVSync);
		// Initialize AssetManager class
		AssetManager::initialize();
		/// Initialize GuiManager
		GuiManager::initialize();

		// Register GLFW callbacks
		GLCall(glfwSetKeyCallback(Renderer::activeWindow, &callbackKeyboard));
		GLCall(glfwSetMouseButtonCallback(Renderer::activeWindow, &callbackMouseButton));
		GLCall(glfwSetCursorPosCallback(Renderer::activeWindow, &callbackMouseMotion));
		GLCall(glfwSetWindowSizeCallback(Renderer::activeWindow, &callbackWindowResize));
		GLCall(glfwSetWindowPosCallback(Renderer::activeWindow, &callbackWindowPos));
		GLCall(glfwSetScrollCallback(Renderer::activeWindow, &callbackMouseScroll));
		GLCall(glfwSetCharCallback(Renderer::activeWindow, &callbackCharacterInput));

		// Initialize random engine
		auto rd = std::random_device{};
		Engine::randomEngine = std::default_random_engine{ rd() };

		// Initialize draw timer
		drawTimer.setMaxBacklog(0.05);

		return true;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::terminate()
	{
		GuiManager::terminate();
		AssetManager::terminate();
		//NetworkManager::cleanup();
		Renderer::terminate();
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setActiveScene(Scene& scene)
	{
		activeScene = &scene;
		Engine::lastUpdateTime = std::chrono::steady_clock::now();
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::startup()
	{
		Engine::lastUpdateTime = std::chrono::steady_clock::now();
		// Main loop
		running = true;
		while (!glfwWindowShouldClose(Renderer::activeWindow) && running)
		{
			// Compute time since last update
			auto now = std::chrono::steady_clock::now();
			const double dt = std::chrono::duration<double>(now - Engine::lastUpdateTime).count();
			Engine::lastUpdateTime = now; // Needs to be before update(), since setActiveScene() also sets this
			// Update active scene
			activeScene->update(dt);
			if (glfwGetWindowAttrib(Renderer::activeWindow, GLFW_ICONIFIED)) {
				// Window is minimized. We don't need to draw anything, but we should still
				// wait s.t. we dont spin and use 100% of the CPU
				glfwWaitEventsTimeout(1.0 / 120.0); // Also processes events
			}
			else {
				if (drawTimer.tick(dt).first) {
					// Render scene!
					Renderer::clear();
					activeScene->draw();
					Renderer::swapBuffers();
				}
				else {
					// It is too early for the next frame. We can sleep!
					std::this_thread::sleep_for(std::chrono::duration<double>(drawTimer.getTimeUntilNextTick()));
				}
			}
			// Poll for and process events
			GLCall(glfwPollEvents());
		}
	}

	void Engine::setVSync(bool enable)
	{
		Engine::isEnabledVSync = enable;
		glfwSwapInterval(enable ? 1 : 0);
	}
	
	Vec2d Engine::getMousePosition()
	{
		Vec2d position{};
		glfwGetCursorPos(Renderer::activeWindow, &position.x, &position.y);
		return position;
	}

	void Engine::setMaxFramesPerSecond(unsigned int framesPerSecond)
	{
		drawTimer.setFramesPerSecond(framesPerSecond);
	}
	
	unsigned int Engine::getMaxFramesPerSecond()
	{
		return static_cast<unsigned int>(std::round(drawTimer.getFramesPerSecond()));
	}
	//------------------------------------------------------------------------------------------------------
	Vec2<unsigned int> Engine::getDPI()
	{
		Vec2<unsigned int> result{};
		HRESULT temp = GetDpiForMonitor(
			MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY),
			MDT_EFFECTIVE_DPI,
			&result.x,
			&result.y
		);
		if (temp != S_OK) {
			warningLogger << LOGGER::BEGIN << "Was unable to determine monitor DPI. Using default DPI." << LOGGER::ENDL;
			return Vec2<unsigned int>(10, 10);
		}
		return result;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setWindowSize(Vec2i windowSize)
	{
		// Clip window to native screen dimensions if it is too large
		Vec2i nativeScreenDims = Renderer::getNativeScreenDimensions();
		if (nativeScreenDims.x < windowSize.x)
			windowSize.x = nativeScreenDims.x;
		if (nativeScreenDims.y < windowSize.y)
			windowSize.y = nativeScreenDims.y;
		GLCall(glfwSetWindowSize(Renderer::activeWindow, windowSize.x, windowSize.y));
	}
	//------------------------------------------------------------------------------------------------------
	/// Helper function for setWindowPosition that determines if the given window is visible on any monitor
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
	
	void Engine::setWindowPosition(Vec2i windowPosition)
	{
		if (!isOnAnyMonitor(windowPosition, Renderer::screenDims)) return;
		GLCall(glfwSetWindowPos(Renderer::activeWindow, windowPosition.x, windowPosition.y));
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<std::string> Engine::getClipboardString()
	{
		const char* text = glfwGetClipboardString(Renderer::activeWindow);
		if (text) return std::string(text);
		return std::nullopt;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::setClipboardString(const std::string& string)
	{
		glfwSetClipboardString(Renderer::activeWindow, string.c_str());
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::stopEngine()
	{
		running = false;
	}
	//------------------------------------------------------------------------------------------------------
	void Engine::addResourceFolderPath(const std::string& path)
	{
		resourcePaths.push_back(addTrailingSlash(path));
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<std::string> Engine::getFullPath(std::string_view path)
	{
		for (const auto& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path);
			if (std::filesystem::exists(fullPath))
				return fullPath;
		}
		if (std::filesystem::exists(path))
			return std::string(path);
		warningLogger << LOGGER::BEGIN << "Could not resolve full path for \"" << path << "\": No such file." << LOGGER::ENDL;
		return {};
	}
	//------------------------------------------------------------------------------------------------------
	const std::string& Engine::getDefaultResourcePath()
	{
		static std::string emptyString = "";
		return Engine::resourcePaths.empty() ? emptyString : Engine::resourcePaths[0];
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<Buffer> Engine::loadFileRelativeToResourcePath(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path);
			if (std::filesystem::exists(fullPath)) {
				return Buffer::loadFromFile(fullPath);
			}
		}
		warningLogger << LOGGER::BEGIN << "Could not find file \"" << path << "\" relative to resource folders." << LOGGER::ENDL;
		return std::nullopt;
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::doesFileExistsRelativeToResourcePath(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path);
			if (std::filesystem::exists(fullPath)) {
				return true;
			}
		}
		return false;
	}
	//------------------------------------------------------------------------------------------------------
	std::optional<nlohmann::json> Engine::loadJSONRelativeToResourcePath(std::string_view path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + std::string(path);
			if (std::filesystem::exists(fullPath)) {
				try
				{
					return loadJson(fullPath);
				}
				catch (const std::exception& e)
				{
					warningLogger << LOGGER::BEGIN << e.what() << LOGGER::ENDL;
					return std::nullopt;
				}
			}
		}
		warningLogger << LOGGER::BEGIN << "Could not find file \"" << path << "\" relative to resource folders." << LOGGER::ENDL;
		return std::nullopt;
	}
	//------------------------------------------------------------------------------------------------------
	bool Engine::saveJSONRelativeToResourcePath(const nlohmann::json& json, const std::string& path)
	{
		for (const std::string& resourcePath : resourcePaths) {
			std::string fullPath = resourcePath + path;
			if (std::filesystem::exists(fullPath)) {
				try
				{
					saveJson(json, fullPath);
					return true;
				}
				catch (const std::exception&) 
				{
					return false;
				}
			}
		}
		if (!resourcePaths.empty()) {
			std::string fullPath = resourcePaths.front() + path;
			try
			{
				saveJson(json, fullPath);
				return true;
			}
			catch (const std::exception&) 
			{
				return false;
			}
		}
		return false;
	}
	//------------------------------------------------------------------------------------------------------
}

