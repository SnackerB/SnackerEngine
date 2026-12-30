#include "Utility/Json.h"

#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace SnackerEngine
{

	nlohmann::json readJson(const std::string& filePath)
	{
		std::ifstream file(filePath);
		if (!file.is_open()) {
			throw std::runtime_error(std::string("Could not locate file at ") + filePath);
		}
		nlohmann::json data = nlohmann::json::parse(file, nullptr, false);
		if (data.is_discarded())
		{
			throw std::runtime_error(std::string("Could not parse json file at ") + filePath);
		}
		return data;
	}

	void writeJson(const nlohmann::json& json, const std::string& filePath)
	{
		std::ofstream file(filePath);
		if (!file.is_open()) {
			throw std::runtime_error(std::string("Could not open file for writing at ") + filePath);
		}
		file << json.dump();
		if (!file) throw std::runtime_error("Something went wrong while writing to file at " + filePath);
	}

	bool isOfType(const nlohmann::json& json, JsonTag<std::string>)
	{
		return json.is_string();
	}
	bool isOfType(const nlohmann::json& json, JsonTag<std::size_t>)
	{
		return json.is_number_unsigned() || (json.is_number_integer() && json.get<std::int64_t>() >= 0);
	}
	bool isOfType(const nlohmann::json& json, JsonTag<int>)
	{
		if (json.is_number_integer()) {
			const std::int64_t value = json.get<std::int64_t>();
			return value >= std::numeric_limits<int>::min() && value <= std::numeric_limits<int>::max();
		}
		return false;
	}
	bool isOfType(const nlohmann::json& json, JsonTag<long long int>)
	{
		if (json.is_number_integer()) {
			const std::int64_t value = json.get<std::int64_t>();
			return value >= std::numeric_limits<long long int>::min() && value <= std::numeric_limits<long long int>::max();
		}
		return false;
	}
	bool isOfType(const nlohmann::json& json, JsonTag<unsigned int>)
	{
		if (json.is_number_unsigned()) return json.get<std::uint64_t>() <= std::numeric_limits<unsigned int>::max();
		if (json.is_number_integer()) {
			const std::int64_t value = json.get<std::int64_t>();
			return value >= 0 && value <= std::numeric_limits<unsigned int>::max();
		}
		return false;
	}
	bool isOfType(const nlohmann::json& json, JsonTag<float>)
	{
		return json.is_number();
	}
	bool isOfType(const nlohmann::json& json, JsonTag<double>)
	{
		return json.is_number();
	}
	bool isOfType(const nlohmann::json& json, JsonTag<bool>)
	{
		return json.is_boolean();
	}

	std::string parseJson(const nlohmann::json& json, JsonTag<std::string>)
	{
		return static_cast<std::string>(json);
	}
	std::size_t parseJson(const nlohmann::json& json, JsonTag<std::size_t>)
	{
		return static_cast<std::size_t>(json);
	}
	int parseJson(const nlohmann::json& json, JsonTag<int>)
	{
		return static_cast<int>(json);
	}
	long long int parseJson(const nlohmann::json& json, JsonTag<long long int>)
	{
		return static_cast<long long int>(json);
	}
	unsigned int parseJson(const nlohmann::json& json, JsonTag<unsigned int>)
	{
		return static_cast<unsigned int>(json);
	}
	float parseJson(const nlohmann::json& json, JsonTag<float>)
	{
		return static_cast<float>(json);
	}
	double parseJson(const nlohmann::json& json, JsonTag<double>)
	{
		return static_cast<double>(json);
	}
	bool parseJson(const nlohmann::json& json, JsonTag<bool>)
	{
		return static_cast<bool>(json);
	}

	nlohmann::json toJson(const std::string& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const std::size_t& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const int& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const long long int& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const unsigned int& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const float& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const double& value)
	{
		return nlohmann::json(value);
	}
	nlohmann::json toJson(const bool& value)
	{
		return nlohmann::json(value);
	}

}