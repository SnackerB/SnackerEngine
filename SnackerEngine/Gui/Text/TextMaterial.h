#pragma once

#include "Graphics/Material.h"
#include "Gui/Text/Font.h"
#include "Graphics/Color.h"

namespace SnackerEngine
{

	class TextMaterial : public Material
	{
	public:
		TextMaterial() = default;
		TextMaterial(const Shader& shader, const Font& font, const Color4f& color);
		void setFont(const Font& font);
	};
}