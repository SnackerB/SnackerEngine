#include "SERPID.h"
#include "Utility/Formatting.h"
#include "Utility/Json.h"
#include "Utility/Random.h"

namespace SnackerEngine
{

	const SERPID SERPID::SERVER_ID = 0;

	SERPID getRandomSerpID()
	{
		return SERPID(static_cast<unsigned>(SnackerEngine::randomInteger(1, 9999)));
	}

	template<>
	std::string to_string(const SERPID& serpID)
	{
		std::string result = std::to_string(static_cast<unsigned int>(serpID));
		while (result.size() < 4) {
			result = "0" + result;
		}
		return result;
	}

	template<> 
	std::optional<SERPID> from_string(std::string_view string_view)
	{
		if (string_view.length() != 4) return {};
		const std::optional<unsigned int> id = from_string<unsigned int>(string_view);
		if (!id.has_value()) return std::nullopt;
		return SERPID(id.value());
	}

	bool isOfType(const nlohmann::json& json, JsonTag<SERPID> tag)
	{
		return isOfType(json, JsonTag<unsigned int>{}) && 
			parseJson(json, JsonTag<unsigned int>{}) < 10000;
	}

	SERPID parseJson(const nlohmann::json& json, JsonTag<SERPID> tag)
	{
		return static_cast<unsigned int>(json);
	}

}