#pragma once

#include "Utility/Json.h"

namespace SnackerEngine
{
	/// Enum for horizontal alignment
	enum class AlignmentHorizontal
	{
		LEFT,
		CENTER,
		RIGHT,
	};

	/// Enum for vertical alignment
	enum class AlignmentVertical
	{
		TOP,
		CENTER,
		BOTTOM
	};

	/// Overloads for JSON parsing
	bool isOfType(const nlohmann::json& json, JsonTag<AlignmentHorizontal>);
	bool isOfType(const nlohmann::json& json, JsonTag<AlignmentVertical>);
	AlignmentHorizontal parseJson(const nlohmann::json& json, JsonTag<AlignmentHorizontal>);
	AlignmentVertical parseJson(const nlohmann::json& json, JsonTag<AlignmentVertical>);
	nlohmann::json toJson(const AlignmentHorizontal& value);
	nlohmann::json toJson(const AlignmentVertical& value);
}