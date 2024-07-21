#pragma once
#include "imgui/imgui.h"

namespace Almond
{
    inline auto operator<(const ImVec2& lhs, const ImVec2& rhs)
    {
        return lhs.x < rhs.x && lhs.y < rhs.y;
    }
}
