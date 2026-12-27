#pragma once

#include "Core/Scene.h"
#include "Utility\Buffer.h"
#include "Utility/Timer.h"

#include <string>
#include <chrono>
#include <vector>
#include <optional>
#include <string_view>
#include <memory>
#include <concepts>
#include "External\nlohmann_json\json.hpp"

//----------------------------------------------------------------------------------------------------------
/// Forward declaration of GLFWindow class
struct GLFWwindow;
//----------------------------------------------------------------------------------------------------------
namespace SnackerEngine
{
	/// Settings the Engine is started with
	struct EngineSettings
	{
		/// Size of the window in pixels
		Vec2i windowSize{ 1200, 700 };
		/// Title of the window
		std::string windowName = "SnackerEngine";
		/// Path to the resource folder. If empty, the engine searches for a folder named "resources"
		std::string resourceFolderPath = "";
		/// Whether VSync is turned on
		bool vSync = true;
		/// Limits the frame rate, 0 means no limit
		unsigned int maxFramesPerSecond = 0;
	};
	//------------------------------------------------------------------------------------------------------
	/// This is the main class for controlling the engine!
	/// Note that this is a purely static class
	class Engine
	{
		/// Path to resource folder
		inline static std::vector<std::string> resourcePaths{};
		/// Currently active scene
		inline static std::unique_ptr<Scene> activeScene = nullptr;
		/// Scene that replaces the active scene before the next update
		inline static std::unique_ptr<Scene> nextScene = nullptr;
		/// The last time the active scene was updated
		inline static std::chrono::steady_clock::time_point lastUpdateTime{};
		/// bool that decides if the engine is currently running
		inline static bool running;
		/// Whether VSync is turned on
		inline static bool isEnabledVSync{ true };
		/// Timer for capping draw fps and computing updates.
		inline static Timer drawTimer{};

		/// Determines the resource path. Prints info/error about the location of the path
		static bool determineResourcePath(const std::string& resourceFolderPath = "");
		/// Callback functions
		static void callbackKeyboard(GLFWwindow* window, int key, int scancode, int action, int mods);
		static void callbackMouseButton(GLFWwindow* window, int button, int action, int mods);
		static void callbackMouseMotion(GLFWwindow* window, double xpos, double ypos);
		static void callbackWindowResize(GLFWwindow* window, int width, int height);
		static void callbackWindowPos(GLFWwindow* window, int posX, int posY);
		static void callbackMouseScroll(GLFWwindow* window, double xoffset, double yoffset);
		static void callbackCharacterInput(GLFWwindow* window, unsigned int codepoint);
		/// Helper function that sets the window size
		static void onUpdateWindowSize(Vec2i windowSize);
		/// Helper function that searches all resource folders for the given file. 
		/// Returns the full path if the file was found.
		static std::optional<std::string> findInResourceFolders(std::string_view path);

		/// Initializes the engine and creates a window
		static bool initialize(const EngineSettings& settings);
		/// Destroys all scenes and terminates the engine
		static void terminate();
		/// Runs the main loop
		static void mainLoop();
		/// Destroys the active scene and starts the next scene
		static void startNextScene();
	public:
		/// Starts the engine with a scene of the given type and runs it until the window is closed or stopEngine() is
		/// called. The scene is constructed with the given arguments. Returns 0, or -1 if the engine could not be started.
		template<std::derived_from<Scene> FirstScene, typename... Args>
		static int run(const EngineSettings& settings, Args&&... args);
		/// Replaces the active scene. This can be called at any time, the change happens before the next update.
		static void changeScene(std::unique_ptr<Scene> scene);
		/// Enables or disables VSync. Only call after initialize().
		static void setVSync(bool enable);
		/// Returns whether VSync is enabled
		static bool getVSync() { return isEnabledVSync; }
		/// Limits the frame rate, 0 means no limit. Works together with VSync.
		static void setMaxFramesPerSecond(unsigned int framesPerSecond);
		static unsigned int getMaxFramesPerSecond();
		/// Returns the x and y dpi of the monitor the engine is run on
		static Vec2<unsigned int> getDPI();
		/// Returns the mouse position
		static Vec2d getMousePosition();
		/// Sets the window size
		static void setWindowSize(Vec2i windowSize);
		/// Sets the window position
		static void setWindowPosition(Vec2i windowPosition);
		/// Returns the current string stored in the clipboard
		static std::optional<std::string> getClipboardString();
		/// Sets the given string to be stored in the clipboard
		static void setClipboardString(const std::string& string);
		/// Stops the engine, can be called by scenes, eg. when a "Return to Desktop" button is clicked
		static void stopEngine();
		/// Adds a new resource folder path. Paths are relative to the working directory (searched first) 
		/// or executable
		static void addResourceFolderPath(const std::string& path);
		/// Checks if the given file exists relative to any of the known resource folder
		/// paths. If it does, the full path is returned (relative to the working directory (searched first)
		/// or executable). If it does not, an empty optional is returned instead
		static std::optional<std::string> getFullPath(std::string_view path);
		/// Returns the default resource path (the first of the known resource paths)
		static const std::string& getDefaultResourcePath();
		/// Loads a file relative to the resource path. Returns an empty optional if anything fails
		static std::optional<Buffer> loadFileRelativeToResourcePath(std::string_view path);
		/// Checks if the given file exists relative to the resource path.
		static bool doesFileExistsRelativeToResourcePath(std::string_view path);
		/// Loads and parses a json file relative to the resource path. Returns an
		/// empty optional if anything fails
		static std::optional<nlohmann::json> loadJsonRelativeToResourcePath(std::string_view path);
		/// Saves json into a file relative to the resource path. Returns true on success
		static bool saveJsonRelativeToResourcePath(const nlohmann::json& json, const std::string& path);
		/// Deleted constructor: this is a static class!
		Engine() = delete;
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
	//------------------------------------------------------------------------------------------------------
}