#pragma once

#include "Almond/Core/UUID.h"
#include "Almond/Scene/Entity.h"

#include <unordered_map>

namespace Almond
{
    class SelectionManager
    {
    public:
        static void Select(UUID contextID, UUID selectionID);
        static bool IsSelected(const UUID& selectionID);
        static bool IsSelected(UUID contextID, const UUID& selectionID);
        static bool IsEntityOrAncestorSelected(const Entity& entity);
        static bool IsEntityOrAncestorSelected(const UUID& contextID, const Entity& entity);
        static void Deselect(UUID selectionID);
        static void Deselect(UUID contextID, const UUID& selectionID);
        static void DeselectAll();
        static void DeselectAll(UUID context);
        static UUID GetSelection(const UUID &contextID, size_t index);

        static size_t GetSelectionCount(const UUID& contextID);
        static const std::vector<UUID>& GetSelections(const UUID &contextID) { return s_Contexts[contextID]; }

    private:
        inline static std::unordered_map<UUID, std::vector<UUID>> s_Contexts;
    };
}
