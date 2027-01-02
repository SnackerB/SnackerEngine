#include "Core/ResourceDirectories.h"
#include "Core/Log.h"

#include <filesystem>
#ifdef _WIN32
#include <Windows.h>
#endif

namespace SnackerEngine 
{

	std::optional<std::string> ResourceDirectories::find(std::string_view path)
	{
		if (std::filesystem::path(path).is_absolute()) {
			if (std::filesystem::is_regular_file(path)) return std::string(path);
			return std::nullopt;
		}
		for (const std::string& dir : directories) {
			std::string fullPath = dir + std::string(path);
			if (std::filesystem::is_regular_file(fullPath)) return fullPath;
		}
		return std::nullopt;
	}

	/// Helper function that adds a trailing slash to the end of a path
	static std::string addTrailingSlash(std::string path)
	{
		if (!path.empty() && path.back() != '/' && path.back() != '\\') path += '/';
		return path;
	}

	bool ResourceDirectories::initialize(const std::string& resourceDirectoryPath)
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
		if (!resourceDirectoryPath.empty()) candidates.insert(candidates.begin(), resourceDirectoryPath);
		// First check relative to the working directory, then relative to the executable
		std::filesystem::path basePathWorkingDir = std::filesystem::path{};
		std::filesystem::path basePathExecutable;
#ifdef _WIN32
		wchar_t pathExecutable[MAX_PATH]{};
		GetModuleFileNameW(nullptr, pathExecutable, MAX_PATH);
		basePathExecutable = std::filesystem::path(pathExecutable).parent_path();
#else
		basePathExecutable = std::filesystem::read_symlink("/proc/self/exe").parent_path();
#endif
		for (const std::string& candidate : candidates)
		{
			for (const std::filesystem::path& basePath : { basePathWorkingDir, basePathExecutable })
			{
				const std::filesystem::path path = basePath / candidate;
				if (!std::filesystem::is_directory(path)) continue;
				if (!resourceDirectoryPath.empty() && candidate != resourceDirectoryPath)
					warningLogger << LOGGER::BEGIN << "Could not find resource directory \"" << resourceDirectoryPath << "\"." << LOGGER::ENDL;
				// Convert path to string and add trailing slash
				directories = { addTrailingSlash(std::filesystem::absolute(path).string()) };
				infoLogger << LOGGER::BEGIN << "Resource directory: \"" << directories[0] << "\"" << LOGGER::ENDL;
				return true;
			}
		}
		errorLogger << LOGGER::BEGIN << "Could not find resource directory!" << LOGGER::ENDL;
		return false;
	}

	void ResourceDirectories::addDirectory(const std::string& path)
	{
		directories.push_back(addTrailingSlash(std::filesystem::absolute(path).string()));
	}

	std::optional<std::string> ResourceDirectories::getFullPath(std::string_view path)
	{
		std::optional<std::string> fullPath = find(path);
		if (fullPath.has_value()) return fullPath;
		warningLogger << LOGGER::BEGIN << "Could not resolve full path for \"" << path << "\": No such file." << LOGGER::ENDL;
		return std::nullopt;
	}

	std::string ResourceDirectories::getFullPathForWriting(std::string_view path, bool createMissingDirs)
	{
		// The file already exists (find also works for absolute paths)
		if (std::optional<std::string> existing = find(path)) return *existing;
		const bool isAbsolute = std::filesystem::path(path).is_absolute();
		const std::string fullPath = isAbsolute ? std::string(path) : getDefaultDirectory() + std::string(path);
		if (createMissingDirs) {
			// Create missing directories
			std::error_code error;
			std::filesystem::create_directories(std::filesystem::path(fullPath).parent_path(), error);
			if (error) warningLogger << LOGGER::BEGIN << "Could not create the directory for \"" << fullPath << "\": " << error.message() << LOGGER::ENDL;
		}
		return fullPath;
	}

	const std::string& ResourceDirectories::getDefaultDirectory()
	{
		static const std::string emptyString = "";
		return directories.empty() ? emptyString : directories[0];
	}

	std::optional<Buffer> ResourceDirectories::loadFile(std::string_view path)
	{
		std::optional<std::string> fullPath = getFullPath(path);
		if (fullPath.has_value()) return Buffer::loadFromFile(fullPath.value());
		return std::nullopt;
	}

	bool ResourceDirectories::doesFileExist(std::string_view path)
	{
		return find(path).has_value();
	}

	std::optional<nlohmann::json> ResourceDirectories::readJson(std::string_view path)
	{
		std::optional<std::string> fullPath = getFullPath(path);
		if (!fullPath.has_value()) return std::nullopt;
		try
		{
			return SnackerEngine::readJson(fullPath.value());
		}
		catch (const std::exception& e)
		{
			warningLogger << LOGGER::BEGIN << e.what() << LOGGER::ENDL;
			return std::nullopt;
		}
	}

	bool ResourceDirectories::writeJson(const nlohmann::json& json, std::string_view path)
	{
		try {
			SnackerEngine::writeJson(json, getFullPathForWriting(path));
			return true;
		}
		catch (const std::exception& e) {
			warningLogger << LOGGER::BEGIN << e.what() << LOGGER::ENDL;
			return false;
		}
	}

}