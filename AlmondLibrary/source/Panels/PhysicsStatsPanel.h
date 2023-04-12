#pragma once

#include "Almond/Editor/EditorPanel.h"
#include "Almond/Physics/PhysicsScene.h"

namespace Almond
{
    class PhysicsStatsPanel : public EditorPanel
    {
    public:
        PhysicsStatsPanel();
        ~PhysicsStatsPanel();

        virtual void SetSceneContext(const Ref<Scene>& context) override;
        virtual void OnImGuiRender(bool& isOpen) override;

    private:
        Ref<PhysicsScene> m_PhysicsScene;
    };
}
