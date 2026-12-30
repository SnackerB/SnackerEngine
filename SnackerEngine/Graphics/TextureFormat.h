#pragma once

namespace SnackerEngine
{

	/// Implemented texture formats. Each format defines which channels are present and
	/// how many bits are used per channel (8: whole numbers from 0 to 255, 32F: floats (hdr))
	class TextureFormat
	{
	public:
		enum Value { R8, RG8, RGB8, RGBA8, R32F, RG32F, RGB32F, RGBA32F };
	private:
		Value value{ R8 };
	public:
		constexpr TextureFormat() = default;
		/// Creates a format (implicitly) from one of the values, e.g. TextureFormat::RGB8
		constexpr TextureFormat(Value value) : value{ value } {}
		/// Allows comparing formats and using them in a switch
		constexpr operator Value() const { return value; }
		/// Returns true if the channels are floats
		constexpr bool isFloat() const { return value == R32F || value == RG32F || value == RGB32F || value == RGBA32F; }
		/// Returns the number of channels (1 to 4)
		constexpr unsigned int getNumberOfChannels() const
		{
			switch (value)
			{
			case R8: case R32F: return 1;
			case RG8: case RG32F: return 2;
			case RGB8: case RGB32F: return 3;
			case RGBA8: case RGBA32F: return 4;
			default: return 1;
			}
		}
		/// Returns the number of bytes per channel (1 or 4)
		constexpr unsigned int getBytesPerChannel() const { return isFloat() ? 4 : 1; }
		/// Returns the number of bytes per pixel
		constexpr unsigned int getBytesPerPixel() const { return getNumberOfChannels() * getBytesPerChannel(); }
	};

}