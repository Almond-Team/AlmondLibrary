#pragma once

#include "EditorPanel.h"
#include "EditorConsole/ConsoleMessage.h"

namespace Almond
{
	class EditorConsolePanel : public EditorPanel
	{
	public:
		EditorConsolePanel();
		~EditorConsolePanel();

		virtual void OnEvent(Event& e) override;
		virtual void OnImGuiRender(bool& isOpen) override;

	private:
		void RenderMenu();
		void RenderConsole();

	private:
		static void PushMessage(const ConsoleMessage& message);

	private:
		bool m_ShouldClearOnPlay = false;
		bool m_CollapseMessages = false;
		bool m_NewMessageAdded = false;

		static constexpr uint32_t s_MessageBufferCapacity = 500;

		std::array<ConsoleMessage, s_MessageBufferCapacity> m_MessageBuffer;
		uint32_t m_MessageBufferBegin = 0;
		int32_t m_MessageFilters = static_cast<int16_t>(ConsoleMessage::Category::Info) |
								   static_cast<int16_t>(ConsoleMessage::Category::Warning) |
								   static_cast<int16_t>(ConsoleMessage::Category::Error);

		ConsoleMessage* m_SelectedMessage = nullptr;
		bool m_DisplayMessageInspector = false;
		bool m_IsMessageInspectorHovered = false;
	private:
		friend class EditorConsoleSink;
	};
}
