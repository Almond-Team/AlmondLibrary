#include "alpch.h"
#include "EditorConsolePanel.h"

#include "Almond/Events/SceneEvents.h"
#include "Almond/Editor/EditorResources.h"

#include "Almond/ImGui/ImGui.h"

namespace Almond
{
	static EditorConsolePanel* s_Instance = nullptr;

	static ImVec4 s_InfoButtonOnTint = ImVec4(0.0f, 0.431372549f, 1.0f, 1.0f);
	static ImVec4 s_WarningButtonOnTint = ImVec4(1.0f, 0.890196078f, 0.0588235294f, 1.0f);
	static ImVec4 s_ErrorButtonOnTint = ImVec4(1.0f, 0.309803922f, 0.309803922f, 1.0f);
	static ImVec4 s_NoTint = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

	EditorConsolePanel::EditorConsolePanel()
	{
		AL_CORE_ASSERT(s_Instance == nullptr);
		s_Instance = this;
	}

	EditorConsolePanel::~EditorConsolePanel()
	{
		s_Instance = nullptr;
	}

	void EditorConsolePanel::OnEvent(Event& event)
	{
		EventDispatcher dispatcher(event);
		dispatcher.Dispatch<ScenePreStartEvent>([this](ScenePreStartEvent& e)
		{
			if (m_ShouldClearOnPlay)
			{
				m_MessageBufferBegin = 0;
			}
			return false;
		});
	}

	void EditorConsolePanel::OnImGuiRender(bool& isOpen)
	{
		ImGui::Begin("Log", &isOpen);
		RenderMenu();
		ImGui::Separator();
		RenderConsole();
		ImGui::End();
	}

	void EditorConsolePanel::RenderMenu()
	{
		const ImVec4 infoButtonTint = (m_MessageFilters & static_cast<int16_t>(ConsoleMessage::Category::Info)) ? s_InfoButtonOnTint : s_NoTint;
		const ImVec4 warningButtonTint = (m_MessageFilters & static_cast<int16_t>(ConsoleMessage::Category::Warning)) ? s_WarningButtonOnTint : s_NoTint;
		const ImVec4 errorButtonTint = (m_MessageFilters & static_cast<int16_t>(ConsoleMessage::Category::Error)) ? s_ErrorButtonOnTint : s_NoTint;

		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 5));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(5, 3));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.3f, 0.3f, 0.3f, 1.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0, 0, 0, 0));

		if (ImGui::Button("Clear"))
		{
			m_MessageBufferBegin = 0;
		}

		ImGui::SameLine(0.0f, 5.0f);
		ImGui::TextUnformatted("Clear On Play:");
		ImGui::SameLine();
		ImGui::Checkbox("##ClearOnPlay", &m_ShouldClearOnPlay);

		ImGui::SameLine(0.0f, 5.0f);
		ImGui::TextUnformatted("Collapse:");
		ImGui::SameLine();
		ImGui::Checkbox("##CollapseMessages", &m_CollapseMessages);

		constexpr float buttonOffset = 39;
		constexpr float rightSideOffset = 15;

		ImGui::SameLine(ImGui::GetWindowWidth() - (buttonOffset * 3) - rightSideOffset);
		if (UI::ImageButton(EditorResources::InfoIcon, ImVec2(24, 24), ImVec2(0, 0), ImVec2(1, 1), -1, ImVec4(0, 0, 0, 0), infoButtonTint))
		{
			m_MessageFilters ^= static_cast<int16_t>(ConsoleMessage::Category::Info);
		}

		ImGui::SameLine(ImGui::GetWindowWidth() - (buttonOffset * 2) - rightSideOffset);
		if (UI::ImageButton(EditorResources::WarningIcon, ImVec2(24, 24), ImVec2(0, 0), ImVec2(1, 1), -1, ImVec4(0, 0, 0, 0), warningButtonTint))
		{
			m_MessageFilters ^= static_cast<int16_t>(ConsoleMessage::Category::Warning);
		}

		ImGui::SameLine(ImGui::GetWindowWidth() - (buttonOffset * 1) - rightSideOffset);
		if (UI::ImageButton(EditorResources::ErrorIcon, ImVec2(24, 24), ImVec2(0, 0), ImVec2(1, 1), -1, ImVec4(0, 0, 0, 0), errorButtonTint))
		{
			m_MessageFilters ^= static_cast<int16_t>(ConsoleMessage::Category::Error);
		}

		ImGui::PopStyleColor(3);
		ImGui::PopStyleVar(2);
	}

	void EditorConsolePanel::RenderConsole()
	{
		ImGui::BeginChild("LogMessages");

		if (m_MessageBufferBegin == 0)
		{
			m_DisplayMessageInspector = false;
			m_SelectedMessage = nullptr;
		}

		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !m_IsMessageInspectorHovered)
		{
			m_DisplayMessageInspector = false;
			m_SelectedMessage = nullptr;
		}

		for (uint32_t i = 0; i < m_MessageBufferBegin; i++)
		{
			const auto& msg = m_MessageBuffer[i];
			if (m_MessageFilters & static_cast<int16_t>(msg.GetCategory()))
			{
				ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 5));

				if (i % 2 == 0)
				{
					ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(ImVec4(0.20f, 0.20f, 0.20f, 1.0f)));
				}

				ImGui::BeginChild(i + 1, ImVec2(0, ImGui::GetFontSize() * 1.75F), false, ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysUseWindowPadding);

				if (ImGui::IsWindowHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
				{
					m_SelectedMessage = &m_MessageBuffer[i];
					m_DisplayMessageInspector = true;
				}

				std::string messageText = msg.GetMessage();

				if (ImGui::BeginPopupContextWindow())
				{
					if (ImGui::MenuItem("Copy"))
					{
						ImGui::SetClipboardText(messageText.c_str());
					}

					ImGui::EndPopup();
				}

				if (msg.GetCategory() == ConsoleMessage::Category::Info)
				{
					UI::Image(EditorResources::InfoIcon, ImVec2(24, 24), ImVec2(0, 0), ImVec2(1, 1), s_InfoButtonOnTint);
				}
				else if (msg.GetCategory() == ConsoleMessage::Category::Warning)
				{
					UI::Image(EditorResources::WarningIcon, ImVec2(24, 24), ImVec2(0, 0), ImVec2(1, 1), s_WarningButtonOnTint);
				}
				else if (msg.GetCategory() == ConsoleMessage::Category::Error)
				{
					UI::Image(EditorResources::ErrorIcon, ImVec2(24, 24), ImVec2(0, 0), ImVec2(1, 1), s_ErrorButtonOnTint);
				}

				ImGui::SameLine();

				if (messageText.length() > 200)
				{
					const size_t spacePos = messageText.find_first_of(' ', 200);
					if (spacePos != std::string::npos)
					{
						messageText.replace(spacePos, messageText.length() - 1, "...");
					}
				}

				ImGui::TextUnformatted(messageText.c_str());

				if (m_CollapseMessages && msg.GetCount() > 1)
				{
					ImGui::SameLine(ImGui::GetWindowWidth() - 30);
					ImGui::Text("%d", msg.GetCount());
				}

				ImGui::EndChild();

				if (i % 2 == 0)
				{
					ImGui::PopStyleColor();
				}

				ImGui::PopStyleVar();
			}
		}

		// Audio-scroll to the bottom when a new message is added
		if (m_NewMessageAdded)
		{
			ImGui::SetScrollHereY(1.0f);
			m_NewMessageAdded = false;
		}

		if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY() && !m_DisplayMessageInspector)
		{
			ImGui::SetScrollHereY(1.0f);
		}

		if (m_DisplayMessageInspector && m_SelectedMessage != nullptr)
		{
			// TOOD(Peter): Ensure that this panel is always docked to the bottom of the Log panel
			ImGui::Begin("Message Inspector");

			m_IsMessageInspectorHovered = ImGui::IsWindowHovered();

			ImGui::PushTextWrapPos();
			const auto& msg = m_SelectedMessage->GetMessage();
			ImGui::TextUnformatted(msg.c_str());
			ImGui::PopTextWrapPos();

			ImGui::End();
		}
		else
		{
			m_IsMessageInspectorHovered = false;
		}

		ImGui::EndChild();

	}

	void EditorConsolePanel::PushMessage(const ConsoleMessage& message)
	{
		if (s_Instance == nullptr) return;

		if (message.GetCategory() == ConsoleMessage::Category::None) return;

		if (s_Instance->m_CollapseMessages)
		{
			for (auto& other : s_Instance->m_MessageBuffer)
			{
				if (message.GetMessageID() == other.GetMessageID())
				{
					other.m_Count++;
					return;
				}
			}
		}

		s_Instance->m_MessageBuffer[s_Instance->m_MessageBufferBegin++] = message;
		s_Instance->m_NewMessageAdded = true;

		if (s_Instance->m_MessageBufferBegin == s_MessageBufferCapacity)
		{
			s_Instance->m_MessageBufferBegin = 0;
		}
	}
}
