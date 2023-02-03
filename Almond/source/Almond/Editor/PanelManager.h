#pragma once

#include <ranges>

#include "Almond/Core/Base.h"
#include "Almond/Core/Logger/Log.h"
#include "Almond/Core/Hash.h"

#include "EditorPanel.h"

#include <unordered_map>
#include <utility>

namespace Almond
{
	struct PanelData
	{
		const char* ID = "";
		const char* Name = "";
		Ref<EditorPanel> Panel = nullptr;
		bool IsOpen = false;
	};

<<<<<<< HEAD
	// NOTE(Peter): For now this just corresponds to what menu the panel will be listed in (in Almond Library)
=======
	// NOTE(Peter): For now this just corresponds to what menu the panel will be listed in (in Hazelnut)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	enum class PanelCategory
	{
		Edit, View, _COUNT
	};

	class PanelManager
	{
	public:
		PanelManager() = default;
		~PanelManager()
		{
			for (auto& map : m_Panels)
			{
				map.clear();
			}
		}

		template<typename TPanel>
		Ref<TPanel> AddPanel(PanelCategory category, const PanelData& panelData)
		{
			static_assert(std::is_base_of_v<EditorPanel, TPanel>, "PanelManager::AddPanel requires TPanel to inherit from EditorPanel");

			auto& panelMap = m_Panels[static_cast<size_t>(category)];

			const uint32_t id = Hash::GenerateFNVHash(panelData.ID);
			if (panelMap.contains(id))
			{
				AL_CORE_ERROR_TAG("PanelManager", "A panel with the id '{0}' has already been added.", panelData.ID);
				return nullptr;
			}

			panelMap[id] = panelData;
			return panelData.Panel.As<TPanel>();
		}

		template<typename TPanel, typename... TArgs>
		Ref<TPanel> AddPanel(PanelCategory category, const char* strID, bool isOpenByDefault, TArgs&&... args)
		{
			return AddPanel<TPanel>(category, PanelData{ strID, strID, Ref<TPanel>::Create(std::forward<TArgs>(args)...), isOpenByDefault });
		}

		template<typename TPanel, typename... TArgs>
		Ref<TPanel> AddPanel(PanelCategory category, const char* strID, const char* displayName, bool isOpenByDefault, TArgs&&... args)
		{
			return AddPanel<TPanel>(category, PanelData{ strID, displayName, Ref<TPanel>::Create(std::forward<TArgs>(args)...), isOpenByDefault });
		}

		template<typename TPanel>
		Ref<TPanel> GetPanel(const char* strID)
		{
			static_assert(std::is_base_of_v<EditorPanel, TPanel>, "PanelManager::AddPanel requires TPanel to inherit from EditorPanel");

			const uint32_t id = Hash::GenerateFNVHash(strID);

			for (const auto& panelMap : m_Panels)
			{
				if (!panelMap.contains(id)) continue;
		
				return panelMap.at(id).Panel.As<TPanel>();
			}

			AL_CORE_ERROR_TAG("PanelManager", "Couldn't find panel with id '{0}'", strID);
			return nullptr;
		}

		void RemovePanel(const char* strID)
		{
			const uint32_t id = Hash::GenerateFNVHash(strID);
			for (auto& panelMap : m_Panels)
			{
				if (!panelMap.contains(id)) continue;

				panelMap.erase(id);
				return;
			}

			AL_CORE_ERROR_TAG("PanelManager", "Couldn't find panel with id '{0}'", strID);
		}

		void OnImGuiRender()
		{
			for (auto& panelMap : m_Panels)
			{
				for (auto& panelData : panelMap | std::views::values)
				{
					if (panelData.IsOpen)
					{
						panelData.Panel->OnImGuiRender(panelData.IsOpen);
					}
				}
			}
		}

		void OnEvent(Event& e)
		{
			for (auto& panelMap : m_Panels)
			{
				for (auto& panelData : panelMap | std::views::values)
				{
					panelData.Panel->OnEvent(e);
				}
			}
		}

		void SetSceneContext(const Ref<Scene>& context)
		{
			for (auto& panelMap : m_Panels)
			{
				for (auto& panelData : panelMap | std::views::values)
				{
					panelData.Panel->SetSceneContext(context);
				}
			}
		}

		void OnLibraryChanged(const Ref<Library>& project)
		{
			for (auto& panelMap : m_Panels)
			{
				for (auto& panelData : panelMap | std::views::values)
				{
					panelData.Panel->OnLibraryChanged(project);
				}
			}
		}

		std::unordered_map<uint32_t, PanelData>& GetPanels(PanelCategory category) { return m_Panels[static_cast<size_t>(category)]; }
		const std::unordered_map<uint32_t, PanelData>& GetPanels(PanelCategory category) const { return m_Panels[static_cast<size_t>(category)]; }

	private:
		std::array<std::unordered_map<uint32_t, PanelData>, static_cast<size_t>(PanelCategory::_COUNT)> m_Panels;
	};

}
