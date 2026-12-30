#pragma once

#include <External/nlohmann_json/json.hpp>
#include <optional>
#include <string>
#include <unordered_set>
#include <unordered_map>

namespace SnackerEngine
{
	/// Tries to read a Json file from the given filepath. If the file is not found or the Json file could not
	/// be parsed, a runtime exception is thrown and needs to be caught
	nlohmann::json readJson(const std::string& filePath);

	/// Tries to write a Json file to the given filepath. If an error occurs, a runtime exception is thrown
	/// and needs to be caught
	void writeJson(const nlohmann::json& json, const std::string& filePath);

	/// Struct used only for implementation, enabling the use of function overloading.
	template<class T>
	struct JsonTag {};

	/// Returns true if the given Json is of the given type
	template<typename T> bool isOfType(const nlohmann::json& json, JsonTag<T>) = delete;

	/// Returns an instance of the given type, parsed from the Json. Is guaranteed to not throw
	/// an exception if isOfType<T>(json) returned true.
	template<typename T> T parseJson(const nlohmann::json& json, JsonTag<T>) = delete;

	/// Gives a Json representation, that will be successfully parsed when calling parseJson.
	template<typename T> nlohmann::json toJson(const T& value) = delete;

	/// Returns an instance of the given type, parsed from the Json. If nothing could be parsed, an empty
	/// optional will be returned.
	template<typename T> std::optional<T> parseJson(const nlohmann::json& json)
	{
		if (isOfType(json, JsonTag<T>{})) return parseJson(json, JsonTag<T>{});
		return {};
	}

	/// Parses a value from the given Json file and stores it in the variable "value". 
	/// If nothing could be parsed, value is not changed. Returns true on success.
	template<typename T> bool parseJson(T& value, const nlohmann::json& json)
	{
		if (isOfType(json, JsonTag<T>{})) {
			value = parseJson(json, JsonTag<T>{});
			return true;
		}
		return false;
	}

	/// Struct for keeping track of parameterNames, such that we can print a warning if not all parameters were parsed!
	struct ParameterNameSet {
		std::unordered_set<std::string> parameterNames;
		/// Attributes that were present, but of the wrong type
		std::unordered_set<std::string> invalidParameterNames;
		std::unordered_map<std::string, ParameterNameSet> nestedParameterNameSets;
		ParameterNameSet* getNestedParameterNameSet(const std::string& name) {
			auto it = nestedParameterNameSets.find(name);
			return it == nestedParameterNameSets.end() ? nullptr : &(it->second);
		}
	};

	/// Result of parsing a single attribute
	enum class ParseResult
	{
		PARSED,			///< Attribute found and successfully parsed
		MISSING,		///< Attribute not present in Json
		INVALID_TYPE,	///< Attribute present, but of the wrong type
	};

	/// Parses a value from the given Json file and stores it in the variable "value". 
	/// If nothing could be parsed, the variable is not changed. Additionally, if a set of parameter names
	/// is given and an item of the given name was found, it is erased off the set (this can be used for keeping track
	/// if all values in the file were read!). A corresponding ParseResult is returned. If the given name was found but
	/// the type was wrong, the name is added to parameterNameSet->invalidParameterNames.
	template<typename T> ParseResult parseJson(T& value, const std::string& attributeName, const nlohmann::json& json, ParameterNameSet* parameterNameSet = nullptr)
	{
		auto it = json.find(attributeName);
		if (it == json.end()) return ParseResult::MISSING;
		if (parameterNameSet) parameterNameSet->parameterNames.erase(attributeName);
		if (!isOfType(*it, JsonTag<T>{})) {
			if (parameterNameSet) parameterNameSet->invalidParameterNames.insert(attributeName);
			return ParseResult::INVALID_TYPE;
		}
		value = parseJson(*it, JsonTag<T>{});
		return ParseResult::PARSED;
	}

	/// Parses a value from the given Json file and returns it as an optional.
	/// If nothing could be parsed, std::nullopt is returned. Additionally, if a set of parameter names
	/// is given and an item of the given name was found, it is erased off the set (this can be used for keeping track
	/// if all values in the file were read!)
	template<typename T> std::optional<T> parseJson(const std::string& attributeName, const nlohmann::json& json, ParameterNameSet* parameterNameSet = nullptr)
	{
		auto it = json.find(attributeName);
		if (it == json.end()) return {};
		if (parameterNameSet) parameterNameSet->parameterNames.erase(attributeName);
		if (isOfType(*it, JsonTag<T>{})) return parseJson(*it, JsonTag<T>{});
		if (parameterNameSet) parameterNameSet->invalidParameterNames.insert(attributeName);
		return {};
	}

	/// Overloads for standard types (defined in Json.cpp)
	bool isOfType(const nlohmann::json& json, JsonTag<std::string>);
	bool isOfType(const nlohmann::json& json, JsonTag<std::size_t>);
	bool isOfType(const nlohmann::json& json, JsonTag<int>);
	bool isOfType(const nlohmann::json& json, JsonTag<long long int>);
	bool isOfType(const nlohmann::json& json, JsonTag<unsigned int>);
	bool isOfType(const nlohmann::json& json, JsonTag<float>);
	bool isOfType(const nlohmann::json& json, JsonTag<double>);
	bool isOfType(const nlohmann::json& json, JsonTag<bool>);

	std::string parseJson(const nlohmann::json& json, JsonTag<std::string>);
	std::size_t parseJson(const nlohmann::json& json, JsonTag<std::size_t>);
	int parseJson(const nlohmann::json& json, JsonTag<int>);
	long long int parseJson(const nlohmann::json& json, JsonTag<long long int>);
	unsigned int parseJson(const nlohmann::json& json, JsonTag<unsigned int>);
	float parseJson(const nlohmann::json& json, JsonTag<float>);
	double parseJson(const nlohmann::json& json, JsonTag<double>);
	bool parseJson(const nlohmann::json& json, JsonTag<bool>);

	nlohmann::json toJson(const std::string& value);
	nlohmann::json toJson(const std::size_t& value);
	nlohmann::json toJson(const int& value);
	nlohmann::json toJson(const long long int& value);
	nlohmann::json toJson(const unsigned int& value);
	nlohmann::json toJson(const float& value);
	nlohmann::json toJson(const double& value);
	nlohmann::json toJson(const bool& value);
}