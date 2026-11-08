#include "Utility/Alignment.h"

namespace SnackerEngine
{
	bool isOfType(const nlohmann::json& json, JsonTag<AlignmentHorizontal>)
	{
		if (!json.is_string()) return false;
		if (json == "LEFT" ||
			json == "CENTER" ||
			json == "RIGHT") return true;
		return false;
	}

	AlignmentHorizontal parseJson(const nlohmann::json& json, JsonTag<AlignmentHorizontal>)
	{
		if (json == "LEFT") return AlignmentHorizontal::LEFT;
		if (json == "CENTER") return AlignmentHorizontal::CENTER;
		if (json == "RIGHT") return AlignmentHorizontal::RIGHT;
		return AlignmentHorizontal::CENTER;
	}

	nlohmann::json toJson(const AlignmentHorizontal& value)
	{
		switch (value) {
			case AlignmentHorizontal::LEFT: return nlohmann::json("LEFT");
			case AlignmentHorizontal::CENTER: return nlohmann::json("CENTER");
			case AlignmentHorizontal::RIGHT: return nlohmann::json("RIGHT");
		}
		return nlohmann::json{};
	}

	bool isOfType(const nlohmann::json& json, JsonTag<AlignmentVertical>)
	{
		if (!json.is_string()) return false;
		if (json == "TOP" ||
			json == "CENTER" ||
			json == "BOTTOM") return true;
		return false;
	}

	AlignmentVertical parseJson(const nlohmann::json& json, JsonTag<AlignmentVertical>)
	{
		if (json == "TOP") return AlignmentVertical::TOP;
		if (json == "CENTER") return AlignmentVertical::CENTER;
		if (json == "BOTTOM") return AlignmentVertical::BOTTOM;
		return AlignmentVertical::CENTER;
	}

	nlohmann::json toJson(const AlignmentVertical& value)
	{
		switch (value) {
		case AlignmentVertical::TOP: return nlohmann::json("TOP");
		case AlignmentVertical::CENTER: return nlohmann::json("CENTER");
		case AlignmentVertical::BOTTOM: return nlohmann::json("BOTTOM");
		}
		return nlohmann::json();
	}
}