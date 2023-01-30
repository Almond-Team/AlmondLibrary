#include "alpch.h"
#include "Colors.h"

namespace Colors
{
    static float Convert_sRGB_FromLinear(float linearValue)
    {
        return linearValue <= 0.0031308f
            ? linearValue * 12.92f
            : powf(linearValue, 1.0f / 2.2f) * 1.055f - 0.055f;
    }

    static float Convert_sRGB_ToLinear(float sRGBValue)
    {
        return sRGBValue <= 0.04045f
            ? sRGBValue / 12.92f
            : powf((sRGBValue + 0.055f) / 1.055f, 2.2f);
    }

    ImVec4 ConvertFromSRGB(ImVec4 color)
    {
        return { Convert_sRGB_FromLinear(color.x),
        			Convert_sRGB_FromLinear(color.y),
        			Convert_sRGB_FromLinear(color.z), color.w };
    }

    ImVec4 ConvertToSRGB(ImVec4 color)
    {
        return { std::pow(color.x, 2.2f),
        			std::pow(color.y, 2.2f),
        			std::pow(color.z, 2.2f), color.w };
    }
}
