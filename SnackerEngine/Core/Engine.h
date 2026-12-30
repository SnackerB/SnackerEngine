#pragma once

#include "Core/Scene.h"
#include "Utility/Timer.h"

#include <string>
#include <chrono>
#include <optional>
#include <memory>
#include <concepts>

/// Forward declaration of GLFWwindow struct
struct GLFWwindow;

namespace SnackerEngine
{
	/// Settings the Engine is started with
	struct EngineSettings
	{
		/// Size of the window in pixels
		Vec2i windowSize{ 1200, 700 };
		/// Title of the window
		std::string windowName = "SnackerEngine";
		/// Path to the resource directory. If empty, the engine searches for a directory named "resources"
		std::string resourceDirectoryPath = "";
		/// Whether vSync is turned on
		bool vSync = true;
		/// Limits the frame rate, 0 means no limit
		unsigned int maxFramesPerSecond = 0;
	};

	/// This is the main class for controlling the engine!
	/// Note that this is a purely static class
	class Engine
	{
		/// Currently active scene
		inline static std::unique_ptr<Scene> activeScene = nullptr;
		/// Scene that replaces the active scene before the next update
		inline static std::unique_ptr<Scene> nextScene = nullptr;
		/// The last time the active scene was updated
		inline static std::chrono::steady_clock::time_point lastUpdateTime{};
		/// bool that decides if the engine is currently running
		inline static bool running = false;
		/// Timer for capping draw fps.
		inline static Timer drawTimer{};
		/// Callback functions
		static void callbackKeyboard(GLFWwindow* window, int key, int scancode, int action, int mods);
		static void callbackMouseButton(GLFWwindow* window, int button, int action, int mods);
		static void callbackMouseMotion(GLFWwindow* window, double xpos, double ypos);
		static void callbackWindowResize(GLFWwindow* window, int width, int height);
		static void callbackWindowPosition(GLFWwindow* window, int posX, int posY);
		static void callbackMouseScroll(GLFWwindow* window, double xoffset, double yoffset);
		static void callbackCharacterInput(GLFWwindow* window, unsigned int codepoint);
		/// Initializes the engine
		static bool initialize(const EngineSettings& settings);
		/// Destroys all scenes and terminates the engine
		static void terminate();
		/// Runs the main loop
		static void mainLoop();
		/// Destroys the active scene and starts the next scene
		static void startNextScene();
	public:
		/// Deleted constructor: this is a purely static class!
		Engine() = delete;
		/// Starts the engine with a scene of the given type and runs it until the window is closed or stopEngine() is
		/// called. The scene is constructed with the given arguments. Returns 0, or -1 if the engine could not be started.
		template<std::derived_from<Scene> FirstScene, typename... Args>
		static int run(const EngineSettings& settings, Args&&... args);
		/// Replaces the active scene. This can be called at any time, the change happens before the next update.
		static void changeScene(std::unique_ptr<Scene> scene);
		/// Limits the frame rate, 0 means no limit. Works together with vSync.
		static void setMaxFramesPerSecond(unsigned int framesPerSecond);
		static unsigned int getMaxFramesPerSecond();
		/// Returns the current string stored in the clipboard
		static std::optional<std::string> getClipboardString();
		/// Sets the given string to be stored in the clipboard
		static void setClipboardString(const std::string& string);
		/// Stops the engine, can be called by scenes, e.g. when a "Return to Desktop" button is clicked
		static void stopEngine();
	};

	template<std::derived_from<Scene> FirstScene, typename ...Args>
	inline int Engine::run(const EngineSettings& settings, Args && ...args)
	{
		if (!initialize(settings)) return -1;
		changeScene(std::make_unique<FirstScene>(std::forward<Args>(args)...));
		mainLoop();
		terminate();
		return 0;
	}
}