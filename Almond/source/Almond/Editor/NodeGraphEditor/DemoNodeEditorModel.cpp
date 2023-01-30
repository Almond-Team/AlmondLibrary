#include <alpch.h>
#include "NodeEditorModel.h"

namespace Almond
{
    bool DemoNodeEditorModel::SaveGraphState(const char* data, size_t size)
    {
        m_GraphAsset->GraphState = data;
        return true;
    }

    const std::string& DemoNodeEditorModel::LoadGraphState()
    {
        return m_GraphAsset->GraphState;
    }

    void DemoNodeEditorModel::OnCompileGraph()
    {
        AL_CORE_INFO("Compiling graph...");

        SaveAll();

        if (onCompile)
        {
	        if (auto asset = m_GraphAsset.As<Asset>(); onCompile(asset))
            {
                AL_CORE_INFO("Graph has been compiled.");
            }
            else
            {
                AL_CORE_ERROR("Failed to compile graph!");
            }
        }
        else
        {
            AL_CORE_ERROR("Failed to compile graph!");
        }
    }
}