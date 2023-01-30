#pragma once

#include "Event.h"

#include <sstream>

namespace Almond
{
    class EditorExitPlayModeEvent final : public Event
    {
    public:
        EditorExitPlayModeEvent() = default;

        std::string ToString() const override
        {
            std::stringstream ss;
            ss << "EditorExitPlayModeEvent";
            return ss.str();
        }

        EVENT_CLASS_TYPE(EditorExitPlayMode)
        EVENT_CLASS_CATEGORY(EventCategoryEditor)
    };
}