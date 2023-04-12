#pragma once

#include "Almond/Scene/Scene.h"

#include <unordered_map>

namespace Almond
{
    enum class SelectionContext
    {
        Global = 0, Scene, ContentBrowser, PrefabEditor
    };

    class SelectionManager
    {
    public:
        static void Select(SelectionContext context, const UUID& selectionID);
        static bool IsSelected(const UUID& selectionID);
        static bool IsSelected(SelectionContext context, const UUID& selectionID);
        static bool IsEntityOrAncestorSelected(const Entity entity);
        static bool IsEntityOrAncestorSelected(SelectionContext context, const Entity entity);
        static void Deselect(const UUID& selectionID);
        static void Deselect(SelectionContext context, const UUID& selectionID);
        static void DeselectAll();
        static void DeselectAll(SelectionContext context);
        static UUID GetSelection(SelectionContext context, size_t index);

        static size_t GetSelectionCount(SelectionContext contextID);
        static const std::vector<UUID>& GetSelections(SelectionContext context) { return s_Contexts[context]; }

    private:
        inline static std::unordered_map<SelectionContext, std::vector<UUID>> s_Contexts;
    };
}
