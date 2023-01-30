#include "AssetManagerPanel.h"

#include <ranges>

#include "Almond/ImGui/ImGui.h"
#include "Almond/Asset/AssetRegistry.h"
#include "Almond/Asset/AssetManager.h"

namespace Almond
{
    void AssetManagerPanel::OnImGuiRender(bool& isOpen)
    {
        if (!isOpen) return;

        ImGui::Begin("Asset Manager", &isOpen);
        if (UI::BeginTreeNode("Registry"))
        {
            static char searchBuffer[256];
            ImGui::InputText("##regsearch", searchBuffer, 256);
            UI::BeginPropertyGrid();
            static float columnWidth = 0.0f;
            if (columnWidth == 0.0f)
            {
                const ImVec2 textSize = ImGui::CalcTextSize("File Path");
                columnWidth = textSize.x * 2.0f;
                ImGui::SetColumnWidth(0, columnWidth);
            }

            const auto& assetRegistry = AssetManager::GetAssetRegistry();

            for (const auto& metadata : assetRegistry | std::views::values)
            {
                std::string handle = fmt::format("{0}", metadata.Handle);
                std::string filepath = metadata.FilePath.string();
                std::string type = Utils::AssetTypeToString(metadata.Type);
                if (searchBuffer[0] != 0)
                {
                    std::string searchString = searchBuffer;
                    Utils::String::ToLower(searchString);
                    if (Utils::String::ToLowerCopy(handle).find(searchString) != std::string::npos
                        || Utils::String::ToLowerCopy(filepath).find(searchString) != std::string::npos
                        || Utils::String::ToLowerCopy(type).find(searchString) != std::string::npos)
                    {
                        UI::Property("Handle", static_cast<const std::string&>(handle));
                        UI::Property("File Path", static_cast<const std::string&>(filepath));
                        UI::Property("Type", static_cast<const std::string&>(type));
                        UI::Separator();
                    }
                }
                else
                {
                    UI::Property("Handle", fmt::format("{0}", metadata.Handle));
                    UI::Property("File Path", metadata.FilePath.string());
                    UI::Property("Type", static_cast<const std::string&>(Utils::AssetTypeToString(metadata.Type)));
                    UI::Separator();
                }
            }
            UI::EndPropertyGrid();
            UI::EndTreeNode();
        }
        ImGui::End();
    }
}
