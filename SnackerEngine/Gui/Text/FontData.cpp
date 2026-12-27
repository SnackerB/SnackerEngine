#include "Gui/Text/FontData.h"

namespace SnackerEngine
{
    FontData::~FontData() {}

    void FontData::bind(const unsigned int& slot)
    {
        msdfTexture.bind(slot);
    }
}