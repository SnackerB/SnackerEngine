#include "Graphics/Shader.h"
#include "Core/Log.h"
#include "Core/Engine.h"
#include "Graphics/GLObject.h"

#include <GL/glew.h>
#include <map>
#include <fstream>
#include <sstream>
#include <optional>

namespace SnackerEngine
{

	//======================================================================================================
	// Helper function for loading and compiling shaders
	//======================================================================================================

	enum class ShaderType
	{
		// TODO: Add support for compute shaders
		NONE = -1, VERTEX = 0, FRAGMENT = 1,
	};

	/// Helper function that returns GL_SHADER_TYPE of the given ShaderType
	static unsigned int getShaderTypeGL(ShaderType type) 
	{
		switch (type)
		{
		case SnackerEngine::ShaderType::NONE: return 0;
		case SnackerEngine::ShaderType::VERTEX: return GL_VERTEX_SHADER;
		case SnackerEngine::ShaderType::FRAGMENT: return GL_FRAGMENT_SHADER;
		default: return 0;
		}
	}
	
	/// Helper function that returns the name of the given ShaderType for messages
	static std::string getShaderTypeName(ShaderType type)
	{
		switch (type)
		{
		case ShaderType::VERTEX: return "vertex";
		case ShaderType::FRAGMENT: return "fragment";
		default: return "unknown";
		}
	}

	/// Reads a shader file and replaces each line of the form #include "path" with the content of that file.
	/// Paths are relative to the resource folder. Returns false if a file could not be read.
	static bool readShaderFileAndResolveIncludes(const std::string& path, std::stringstream& result, bool isIncluded = false)
	{
		std::optional<std::string> fullPath = Engine::getFullPath(path);
		if (!fullPath.has_value()) return false;
		std::ifstream stream(fullPath.value());
		if (!stream.is_open()) {
			errorLogger << LOGGER::BEGIN << "Could not open shader file \"" << fullPath.value() << "\"." << LOGGER::ENDL;
			return false;
		}
		// #line tells OpenGL the line number of the next line and the number of the file (0: shader, 1: included file)
		const int fileNumber = isIncluded ? 1 : 0;
		if (isIncluded) result << "#line 1 " << fileNumber << "\n";
		std::string line;
		for (int lineNumber = 1; std::getline(stream, line); ++lineNumber)
		{
			if (line.starts_with("#include")) {
				std::size_t begin = line.find('"');
				std::size_t end = line.rfind('"');
				if (begin == end || !readShaderFileAndResolveIncludes(line.substr(begin + 1, end - begin - 1), result, true)) {
					errorLogger << LOGGER::BEGIN << "Invalid #include in line " << lineNumber << " of \"" << path << "\": " << line << LOGGER::ENDL;
					return false;
				}
				result << "#line " << lineNumber + 1 << " " << fileNumber << "\n";
			}
			else {
				result << line << "\n";
				// #line is only allowed after #version
				if (line.starts_with("#version")) result << "#line " << lineNumber + 1 << " " << fileNumber << "\n";
			}
		}
		return true;
	}

	/// Parses the shader from the given filepath and returns for all found shader types the shader source
	/// code. Reads all parts of the given shader file.
	static std::optional<std::map<ShaderType, std::string>> parseShader(const std::string& path)
	{
		std::stringstream stream;
		if (!readShaderFileAndResolveIncludes(path, stream)) return {};
		std::string line;
		std::map<ShaderType, std::stringstream> shaderSource;
		ShaderType type = ShaderType::NONE;
		while (std::getline(stream, line))
		{
			// switch shader type if the line #shader [shaderType] is found!
			if (line.starts_with("#shader"))
			{
				if (line.starts_with("#shader vertex")) type = ShaderType::VERTEX;
				else if (line.starts_with("#shader fragment")) type = ShaderType::FRAGMENT;
				else {
					errorLogger << LOGGER::BEGIN << "Encountered unknown shader type while parsing a shader at \"" << path << "\": \"" << line << "\"" << LOGGER::ENDL;
					return {};
				}
			}
			// else, add the line to the source code of the current shader type
			else if (type == ShaderType::NONE) {
				// Allow comments and empty lines before the actual shader
				if (!line.starts_with("//") && !line.empty()) {
					errorLogger << LOGGER::BEGIN << "Tried to parse shader at \"" << path << "\" with unspecified ShaderType. Add \"#shader [type]\" to the top of the shader." << LOGGER::ENDL;
					return {};
				}
			}
			else shaderSource[type] << line << "\n";
		}
		// Turn to strings and return
		std::map<ShaderType, std::string> result;
		for (const auto& it : shaderSource) result[it.first] = std::string(it.second.str());
		return result;
	}

	/// Compiles one part of a shader and returns its ID. Returns an empty optional if something went wrong
	static std::optional<unsigned int> compileShader(ShaderType type, const std::string& source)
	{
		unsigned int id = glCreateShader(getShaderTypeGL(type));
		const char* src = source.c_str();
		glShaderSource(id, 1, &src, nullptr);
		glCompileShader(id);
		// Check if compiling was successful
		int success = 0;
		glGetShaderiv(id, GL_COMPILE_STATUS, &success);
		if (!success) {
			int length = 0;
			glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
			std::string message(length, '\0');
			glGetShaderInfoLog(id, length, nullptr, message.data());
			errorLogger << LOGGER::BEGIN << "Failed to compile " << getShaderTypeName(type) << " shader: " << message.c_str() << LOGGER::ENDL;
			glDeleteShader(id);
			return {};
		}
		return id;
	}

	/// Compiles all parts of a shader and links them. Returns an empty optional if something went wrong
	static std::optional<GLObject> createProgram(const std::map<ShaderType, std::string>& sources)
	{
		// Is deleted automatically if something goes wrong
		GLObject program(GLObject::Type::PROGRAM, glCreateProgram());
		for (const auto& [type, source] : sources) {
			std::optional<unsigned int> id = compileShader(type, source);
			if (!id.has_value()) return {};
			glAttachShader(program.getID(), id.value());
			// Is only really deleted together with the program
			glDeleteShader(id.value());
		}
		glLinkProgram(program.getID());
		// Check if linking was successful
		int success = 0;
		glGetProgramiv(program.getID(), GL_LINK_STATUS, &success);
		if (!success) {
			int length = 0;
			glGetProgramiv(program.getID(), GL_INFO_LOG_LENGTH, &length);
			std::string message(length, '\0');
			glGetProgramInfoLog(program.getID(), length, nullptr, message.data());
			errorLogger << LOGGER::BEGIN << "Failed to link shader: " << message.c_str() << LOGGER::ENDL;
			return {};
		}
		return program;
	}

	/// Loads and compiles a shader from separate sources for the vertex and fragment shader.
	/// If vertexShaderPath == fragmentShaderPath, the file is only parsed and compiled once.
	/// Returns an empty optional if something goes wrong
	static std::optional<GLObject> loadAndCompileShader(const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
	{
		bool samePath = (vertexShaderPath == fragmentShaderPath);
		auto vertexSource = parseShader(vertexShaderPath);
		auto fragmentSource = samePath ? vertexSource : parseShader(fragmentShaderPath);
		if (!vertexSource.has_value() || !fragmentSource.has_value())
			return {};
		if (!vertexSource.value().contains(ShaderType::VERTEX)) {
			errorLogger << LOGGER::BEGIN << "Shader at \"" << vertexShaderPath << "\" does not contain a vertex shader." << LOGGER::ENDL;
			return {};
		}
		if (!fragmentSource.value().contains(ShaderType::FRAGMENT)) {
			errorLogger << LOGGER::BEGIN << "Shader at \"" << fragmentShaderPath << "\" does not contain a fragment shader." << LOGGER::ENDL;
			return {};
		}
		std::map<ShaderType, std::string> source{};
		source[ShaderType::VERTEX] = std::move(vertexSource.value()[ShaderType::VERTEX]);
		source[ShaderType::FRAGMENT] = std::move(fragmentSource.value()[ShaderType::FRAGMENT]);
		return createProgram(source);
	}

	//======================================================================================================
	// Shader class implementation
	//======================================================================================================

	/// The data shared by all copies of a shader
	struct ShaderData
	{
		/// The program on the GPU
		GLObject glObject{ GLObject::Type::PROGRAM, 0 };
		/// Path of the file (or, for two paths, path1 + "|" + path2), relative to the resource folder
		std::string name{};
	};
	
	unsigned int Shader::getProgramID() const
	{
		if (data) return data->glObject.getID();
		// Use the default shader if this shader could not be loaded
		if (defaultData) return defaultData->glObject.getID();
		return 0;
	}

	void Shader::initialize()
	{
		// Load default shader!
		defaultData = load(std::string(defaultPath), std::string(defaultPath));
	}

	void Shader::terminate()
	{
		loadedData.clear();
		defaultData = nullptr;
	}

	std::shared_ptr<ShaderData> Shader::load(const std::string& vertexShaderPath, const std::string& fragmentShaderPath)
	{
		std::string name = vertexShaderPath == fragmentShaderPath ? vertexShaderPath : vertexShaderPath + "|" + fragmentShaderPath;
		// First look if the shader is already loaded
		auto it = loadedData.find(name);
		if (it != loadedData.end()) {
			if (auto loaded = it->second.lock()) return loaded;
		}
		// Remove entries of shaders that no longer exist
		std::erase_if(loadedData, [](const auto& entry) { return entry.second.expired(); });
		// Load shader
		std::optional<GLObject> glObject = loadAndCompileShader(vertexShaderPath, fragmentShaderPath);
		if (!glObject.has_value()) {
			errorLogger << LOGGER::BEGIN << "Could not load shader \"" << name << "\"." << LOGGER::ENDL;
			return nullptr;
		}
		auto result = std::make_shared<ShaderData>(std::move(glObject.value()), name);
		loadedData[name] = result;
		return result;
	}

	void Shader::bind() const
	{
		glUseProgram(getProgramID());
	}

	void Shader::unbind()
	{
		glUseProgram(0);
	}

	/// Helper function that returns the location of a uniform, or -1 if it doesn't exist
	static int getUniformLocation(unsigned int programID, const std::string& name)
	{
		int location = glGetUniformLocation(programID, name.c_str());
#ifndef NDEBUG
		if (location == -1)
		{
			warningLogger << LOGGER::BEGIN << "Uniform \"" << name << "\" doesn't exist!" << LOGGER::ENDL;
		}
#endif // NDEBUG
		return location;
	}

	template<>
	void SnackerEngine::Shader::setUniform<float>(const std::string& name, const float& value) const
	{
		glProgramUniform1f(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Vec2f>(const std::string& name, const Vec2f& value) const
	{
		glProgramUniform2f(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.x, value.y);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Vec3f>(const std::string& name, const Vec3f& value) const
	{
		glProgramUniform3f(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.x, value.y, value.z);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Vec4f>(const std::string& name, const Vec4f& value) const
	{
		glProgramUniform4f(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.x, value.y, value.z, value.w);
	}

	template<>
	void SnackerEngine::Shader::setUniform<int>(const std::string& name, const int& value) const
	{
		glProgramUniform1i(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Mat3f>(const std::string& name, const Mat3f& value) const
	{
		glProgramUniformMatrix3fv(this->getProgramID(), getUniformLocation(this->getProgramID(), name), 1, GL_TRUE, &(value.data[0]));
	}

	template<>
	void SnackerEngine::Shader::setUniform<Mat4f>(const std::string& name, const Mat4f& value) const
	{
		glProgramUniformMatrix4fv(this->getProgramID(), getUniformLocation(this->getProgramID(), name), 1, GL_TRUE, &(value.data[0]));
	}

	template<>
	void SnackerEngine::Shader::setUniform<Color3f>(const std::string& name, const Color3f& value) const
	{
		glProgramUniform3f(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.r, value.g, value.b);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Color4f>(const std::string& name, const Color4f& value) const
	{
		glProgramUniform4f(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.r, value.g, value.b, value.alpha);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Vec2i>(const std::string& name, const Vec2i& value) const
	{
		glProgramUniform2i(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.x, value.y);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Vec3i>(const std::string& name, const Vec3i& value) const
	{
		glProgramUniform3i(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.x, value.y, value.z);
	}

	template<>
	void SnackerEngine::Shader::setUniform<Vec4i>(const std::string& name, const Vec4i& value) const
	{
		glProgramUniform4i(this->getProgramID(), getUniformLocation(this->getProgramID(), name), value.x, value.y, value.z, value.w);
	}

	void Shader::setModelViewProjection(const Mat4f& model, const Mat4f& view, const Mat4f& projection) const
	{
		setUniform<Mat4f>("u_model", model);
		setUniform<Mat4f>("u_view", view);
		setUniform<Mat4f>("u_projection", projection);
	}

	bool isOfType(const nlohmann::json& json, JsonTag<Shader> tag)
	{
		return json.is_string() || 
			(json.is_object() && json.size() == 2 && json.contains("vertex") && json.contains("fragment") && json["vertex"].is_string() && json["fragment"].is_string());
	}

	Shader parseJson(const nlohmann::json& json, JsonTag<Shader> tag)
	{
		if (json.is_string()) return Shader(parseJson(json, JsonTag<std::string>{}));
		return Shader(parseJson(json["vertex"], JsonTag<std::string>{}), parseJson(json["fragment"], JsonTag<std::string>{}));
	}

}