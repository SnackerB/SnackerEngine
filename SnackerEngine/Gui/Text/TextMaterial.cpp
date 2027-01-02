#include "Gui/Text/TextMaterial.h"

namespace SnackerEngine
{

	TextMaterial::TextMaterial(const Shader& shader, const Font& font, const Color4f& color)
		: Material(shader)
	{
		set("u_color", color);
		setFont(font);
	}

	void TextMaterial::setFont(const Font& font)
	{
		set("u_msdf", font.getMsdfTexture());
		set("u_pxRange", static_cast<float>(font.getPixelRange()));
		set("u_msdfDims", font.getMsdfDims());
	}
	
}