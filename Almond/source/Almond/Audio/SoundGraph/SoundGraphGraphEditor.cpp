#include "alpch.h"
#include "SoundGraphGraphEditor.h"

#include "SoundGraphNodeEditorModel.h"

#include "Almond/Asset/AssetManager.h"

#include "imgui-node-editor/imgui_node_editor.h"
//#include "imgui-node-editor/builders.h"
<<<<<<< HEAD
//#include "Almond/Vendor/imgui-node-editor/widgets.h"
=======
//#include "Hazel/Vendor/imgui-node-editor/widgets.h"
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

#include "Almond/Editor/EditorResources.h"
#include "choc/text/choc_StringUtilities.h"

namespace ed = ax::NodeEditor;
namespace utils = ax::NodeEditor::Utilities;

namespace Almond
{
	//? This is not ideal, but need to keep ed:IDs away from the globally used NodeEditor header file
	struct NodeGraphEditorBase::ContextState
	{
		bool CreateNewNode = false;
		Pin* NewNodeLinkPin = nullptr;
		Pin* NewLinkPin = nullptr;
		bool DraggingInputField = false;

		ed::NodeId ContextNodeId = 0;
		ed::LinkId ContextLinkId = 0;
		ed::PinId ContextPinId = 0;
	};

	//=============================================================================================
	/// SoundGraph Node Graph Editor
	SoundGraphNodeGraphEditor::SoundGraphNodeGraphEditor()
	{
		SetTitle("SoundGraph Sound");

		TextureProperties clampProps;
		clampProps.SamplerWrap = TextureWrap::Clamp;

		onNodeListPopup = [&](bool searching, std::string_view searchedString)
		{
			Node* newNode = nullptr;

			ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(170, 170, 170, 255));
			if (ImGui::CollapsingHeader("Graph Inputs", ImGuiTreeNodeFlags_DefaultOpen))
			{
				ImGui::PopStyleColor(); // header Text
				ImGui::Separator();


				ImGui::Indent();
				//-------------------------------------------------
				if (searching)
				{
					for (const auto& graphInput : m_Model->GetInputs().GetNames())
					{
						if (UI::IsMatchingSearch("Graph Inputs", searchedString) || UI::IsMatchingSearch(graphInput, searchedString))
						{
							if (ImGui::MenuItem(choc::text::replace(graphInput, "_", " ").c_str()))
							{
								newNode = m_Model->SpawnGraphInputNode(graphInput);
							}
						}
					}
				}
				else
				{
					for (const auto& graphInput : m_Model->GetInputs().GetNames())
					{
						if (ImGui::MenuItem(choc::text::replace(graphInput, "_", " ").c_str()))
						{
							newNode = m_Model->SpawnGraphInputNode(graphInput);
						}
					}
				}

				ImGui::Unindent();
			}
			else
			{
				ImGui::PopStyleColor(); // header Text
			}

			if(newNode) return newNode;
		};
	};
	SoundGraphNodeGraphEditor::~SoundGraphNodeGraphEditor() = default;

	ImGuiWindowFlags SoundGraphNodeGraphEditor::GetWindowFlags()
	{
		return ImGuiWindowFlags_NoCollapse;
	}

	NodeEditorModel* SoundGraphNodeGraphEditor::GetModel()
	{
		return m_Model.get();
	}

	void SoundGraphNodeGraphEditor::SetAsset(const Ref<Asset>& asset)
	{
		m_Model = std::make_unique<SoundGraphNodeEditorModel>(asset.As<SoundGraphAsset>());
		NodeGraphEditorBase::SetAsset(asset);

		const AssetMetadata& metadata = AssetManager::GetMetadata(asset->Handle);
		SetTitle(fmt::format("{}###{}", metadata.FilePath.stem().string(), "SoundGraph Sound").c_str());
	}

	const char* SoundGraphNodeGraphEditor::GetIconForSimpleNode(const std::string& simpleNodeIdentifier) const
	{
		if (choc::text::contains(simpleNodeIdentifier, "Mult")) return "x";
		if (choc::text::contains(simpleNodeIdentifier, "Divide")) return "/";
		if (choc::text::contains(simpleNodeIdentifier, "Add")) return "+";
		if (choc::text::contains(simpleNodeIdentifier, "Subtract")) return "-";
		if (choc::text::contains(simpleNodeIdentifier, "Less")) return "<";
		if (choc::text::contains(simpleNodeIdentifier, "Modulo")) return "%";

		return nullptr;
	}

	void SoundGraphNodeGraphEditor::OnRender()
	{
		ImGui::SetNextWindowClass(GetWindowClass());

		if (ImGui::Begin("Toolbar##SoundGraphGraphEditor", nullptr, ImGuiWindowFlags_NoCollapse))
		{
			EnsureWindowIsDocked(ImGui::GetCurrentWindow());
			DrawToolbar();
		}
		ImGui::End(); // Toolbar

		ImGui::SetNextWindowClass(GetWindowClass());
		if (ImGui::Begin("Graph Details", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
		{
			EnsureWindowIsDocked(ImGui::GetCurrentWindow());
			DrawDetailsPanel();
		}
		ImGui::End(); // VariablesPanel

		ImGui::SetNextWindowClass(GetWindowClass());
		if (ImGui::Begin("Graph Inputs##SoundGraphGraphEditor", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollWithMouse))
		{
			EnsureWindowIsDocked(ImGui::GetCurrentWindow());
			DrawGraphIO();
		}
		ImGui::End(); // VariablesPanel
	}

	void SoundGraphNodeGraphEditor::OnRenderOnCanvas(ImVec2 min, ImVec2 max)
	{
		// Not an ideal check, but there's probably no other case where current
		// playback position is 0 except for when the player isn't playing.
		if (const uint64_t currentMs = m_Model->GetCurrentPlaybackFrame() / 48; currentMs > 0)
		{
			UI::ScopedFont largeFont(ImGui::GetIO().Fonts->Fonts[1]);

			const ImVec2 timeCodePosition({ min.x + 20.0f, min.y + 10.0f });
			const std::string timecodeText = Utils::DurationToString(std::chrono::milliseconds(currentMs));

			ImGui::GetWindowDrawList()->AddText(timeCodePosition, IM_COL32(255, 255, 255, 60), timecodeText.c_str());
		}
	}

	void SoundGraphNodeGraphEditor::DrawToolbar()
	{
		auto* drawList = ImGui::GetWindowDrawList();

		constexpr float spacing = 16.0f;

		ImGui::BeginHorizontal("ToolbarHorizontalLayout", ImGui::GetContentRegionAvail());
		ImGui::Spring(0.0f, spacing);

		// Compile Button
		{
			const int compileIconWidth = EditorResources::CompileIcon->GetWidth() * 0.9f;
			const int compileIconHeight = EditorResources::CompileIcon->GetWidth() * 0.9f;
			if (ImGui::InvisibleButton("compile", ImVec2(compileIconWidth, compileIconHeight)))
			{
				m_Model->CompileGraph();
			}
			UI::DrawButtonImage(EditorResources::CompileIcon, IM_COL32(235, 165, 36, 200),
								IM_COL32(235, 165, 36, 255),
								IM_COL32(235, 165, 36, 120));

			UI::SetTooltip("Compile");

			if (m_Model->IsPlayerDirty())
			{
				UI::ShiftCursorX(-6.0f);
				ImGui::Text("*");
			}
		}

		// Save Button
		{
			const int saveIconWidth = EditorResources::SaveIcon->GetWidth();
			const int saveIconHeight = EditorResources::SaveIcon->GetWidth();

			if (ImGui::InvisibleButton("saveGraph", ImVec2(saveIconWidth, saveIconHeight)))
			{
				m_Model->SaveAll();
			}
			constexpr int iconOffset = 4;
			auto iconRect = UI::GetItemRect();
			iconRect.Min.y += iconOffset;
			iconRect.Max.y += iconOffset;

			UI::DrawButtonImage(EditorResources::SaveIcon, IM_COL32(102, 204, 163, 200),
								IM_COL32(102, 204, 163, 255),
								IM_COL32(102, 204, 163, 120), iconRect);

			UI::SetTooltip("Save graph");
		}

		// Viewport to content
		{
			if (ImGui::Button("Navigate to Content"))
			{
				ed::NavigateToContent();
			}
		}

		const float leftSizeOffset = ImGui::GetCursorPosX();

		ImGui::Spring();

		// Playback butons
		// ---------------

		// Play Button
		{
			if (ImGui::InvisibleButton("PlayGraphButton", ImVec2(ImGui::GetTextLineHeightWithSpacing() + 4.0f,
																 ImGui::GetTextLineHeightWithSpacing() + 4.0f)))
			{
				if (m_Model->IsPlayerDirty())
				{
					m_Model->CompileGraph();
				}

				if (!m_Model->IsPlayerDirty() && m_Model->onPlay)
				{
					m_Model->onPlay();
				}
			}

			UI::DrawButtonImage(EditorResources::PlayIcon, IM_COL32(102, 204, 163, 200),
								IM_COL32(102, 204, 163, 255),
								IM_COL32(102, 204, 163, 120),
								UI::RectExpanded(UI::GetItemRect(), 1.0f, 1.0f));
		}

		// Stop Button
		{
			if (ImGui::InvisibleButton("StopGraphButton", ImVec2(ImGui::GetTextLineHeightWithSpacing() + 4.0f,
																 ImGui::GetTextLineHeightWithSpacing() + 4.0f)))
			{
				if (m_Model->onStop)
				{
					m_Model->onStop();
				}
			}

			UI::DrawButtonImage(EditorResources::StopIcon, IM_COL32(102, 204, 163, 200),
								IM_COL32(102, 204, 163, 255),
								IM_COL32(102, 204, 163, 120),
								UI::RectExpanded(UI::GetItemRect(), -1.0f, -1.0f));
		}

		ImGui::Spring(1.0f, leftSizeOffset);

		ImGui::Spring(0.0f, spacing);
		ImGui::EndHorizontal();
	}

	void SoundGraphNodeGraphEditor::DrawDetailsPanel()
	{
		const auto& io = ImGui::GetIO();
		auto boldFont = io.Fonts->Fonts[0];

		std::vector<ed::NodeId> selectedNodes;
		std::vector<ed::LinkId> selectedLinks;
		selectedNodes.resize(ed::GetSelectedObjectCount());
		selectedLinks.resize(ed::GetSelectedObjectCount());

		const int nodeCount = ed::GetSelectedNodes(selectedNodes.data(), static_cast<int>(selectedNodes.size()));
		const int linkCount = ed::GetSelectedLinks(selectedLinks.data(), static_cast<int>(selectedLinks.size()));

		selectedNodes.resize(nodeCount);
		selectedLinks.resize(linkCount);

		UI::ShiftCursorY(12.0f);
		{
			ImGui::CollapsingHeader("##NODES", ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_Leaf);
			ImGui::SetItemAllowOverlap();
			ImGui::SameLine();
			UI::ShiftCursorX(-8.0f);
			ImGui::Text("NODES");
		}

		if (ImGui::BeginListBox("##nodesListBox", ImVec2(FLT_MIN, 0)))
		{
			for (auto& node : m_Model->GetNodes())
			{
				UI::ScopedID nodeID(node.ID);
				auto start = ImGui::GetCursorScreenPos();

				bool isSelected = std::ranges::find(selectedNodes, ed::NodeId(node.ID)) != selectedNodes.end();
				if (ImGui::Selectable((node.Name + "##" + std::to_string(node.ID)).c_str(), &isSelected))
				{
					if (io.KeyCtrl)
					{
						if (isSelected)
						{
							ed::SelectNode(ed::NodeId(node.ID), true);
						}
						else
						{
							ed::DeselectNode(ed::NodeId(node.ID));
						}
					}
					else
					{
						ed::SelectNode(ed::NodeId(node.ID), false);
					}

					ed::NavigateToSelection();
				}
				if (UI::IsItemHovered() && !node.State.empty())
				{
					ImGui::SetTooltip("State: %s", node.State.c_str());
				}

				//? Display node IDs
				/*auto id = std::string("(") + std::to_string(node.ID) + ")";
				auto textSize = ImGui::CalcTextSize(id.c_str(), nullptr);

				ImGui::SameLine();
				ImGui::SetCursorPosX(ImGui::GetContentRegionMax().x - textSize.x);
				ImGui::Text(id.c_str());*/
			}

			ImGui::EndListBox();
		}
	}

	void SoundGraphNodeGraphEditor::DrawGraphIO()
	{
		const float panelWidth = ImGui::GetContentRegionAvail().x;

		//=============================================================================
		/// Inputs & Outputs

		if (ImGui::BeginChild("Inputs Outputs"))
		{

			auto addInputButton = [&]
			{
				ImGui::SameLine(panelWidth - ImGui::GetFrameHeight() - ImGui::CalcTextSize("+ Output").x);
				if (ImGui::SmallButton("+ Input"))
				{
					m_Model->AddInputToGraph(choc::value::createFloat32(0.0f));
				}
			};

			constexpr int leafFlags = ImGuiTreeNodeFlags_Leaf
				| ImGuiTreeNodeFlags_NoTreePushOnOpen
				| ImGuiTreeNodeFlags_SpanAvailWidth
				| ImGuiTreeNodeFlags_FramePadding
				| ImGuiTreeNodeFlags_AllowItemOverlap;

			constexpr int headerFlags = ImGuiTreeNodeFlags_CollapsingHeader
				| ImGuiTreeNodeFlags_AllowItemOverlap
				| ImGuiTreeNodeFlags_DefaultOpen;

			// INPUTS list
			ImGui::Spacing();
			if (ImGui::CollapsingHeader("INPUTS", headerFlags))
			{
				addInputButton();

				ImGui::TreeNodeEx("Input Action", leafFlags);

				std::string inputToRemove;

				for (auto& input : m_Model->GetInputs().GetNames())
				{
					bool selected = input == m_SelectedInputOutput;
					int flags = selected ? leafFlags | ImGuiTreeNodeFlags_Selected : leafFlags;

					// Colouring text, just because
<<<<<<< HEAD
					ImColor textColour = GetTypeColor(m_Model->GetInputs().GetValue(input));
=======
					ImColor textColour = GetTypeColour(m_Model->GetInputs().GetValue(input));
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

					ImGui::PushStyleColor(ImGuiCol_Text, textColour.Value);
					ImGui::TreeNodeEx(input.c_str(), flags);
					ImGui::PopStyleColor();

					if (ImGui::IsItemClicked())
					{
						m_SelectedInputOutput = input;
					}

					// Remove Input buton
					ImGui::SameLine();
					ImGui::SetCursorPosX(panelWidth - ImGui::GetFrameHeight());

					ImGui::PushID((input + "removeInput").c_str());
					if (ImGui::SmallButton("x"))
					{
						inputToRemove = input;
					}
					ImGui::PopID();
				}

				if (!inputToRemove.empty())
				{
					if (inputToRemove == m_SelectedInputOutput)
					{
						m_SelectedInputOutput = "";
					}
					m_Model->RemoveInputFromGraph(inputToRemove);
				}
			}
			else
			{
				addInputButton();
			}

			auto addOutputButton = [&]
			{
				ImGui::SameLine(panelWidth - ImGui::GetFrameHeight() - ImGui::CalcTextSize("+ Output").x);
				if (ImGui::SmallButton("+ Output"))
				{
					// TODO: add output
					AL_CORE_WARN("Add Output to Graph not implemented.");
				}
			};

			// OUTPUTS list
			if (ImGui::CollapsingHeader("OUTPUTS", headerFlags))
			{
				addOutputButton();

				ImGui::TreeNodeEx("Output Audio", leafFlags);
			}
			else
			{
				addOutputButton();
			}
		}
		ImGui::EndChild();

		//=============================================================================
		/// Details

		ImGui::SetNextWindowClass(GetWindowClass());
		if (ImGui::Begin("Details##SoundGraphNodeGraph"))
		{
			if (!m_SelectedInputOutput.empty())
			{
				ImGui::Spacing();
				ImGui::Spacing();
				ImGui::Indent();

				std::string oldName = m_SelectedInputOutput;
				std::string newName = m_SelectedInputOutput;

				choc::value::Value value = m_Model->GetInputs().GetValue(newName);

				// Name
				{
					static char buffer[128]{};
					memset(buffer, 0, sizeof(buffer));
					memcpy(buffer, m_SelectedInputOutput.data(), std::min(m_SelectedInputOutput.size(), sizeof(buffer)));

					constexpr auto inputTextFlags = ImGuiInputTextFlags_AutoSelectAll
						| ImGuiInputTextFlags_EnterReturnsTrue
						| ImGuiInputTextFlags_CallbackAlways;

					ImGui::Text("Input Name");
					ImGui::SameLine();
					UI::ShiftCursorY(-3.0f);

					// TODO: move this into some sort of utility header
					auto validateName = [](ImGuiInputTextCallbackData* data) -> int
					{
						const auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
						const auto isSafeIdentifierChar = [&isDigit](char c)
						{
							return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == ' ' || isDigit(c);
						};

						const int lastCharPos = glm::max(data->CursorPos - 1, 0);
						const char lastChar = data->Buf[lastCharPos];

						if (data->BufTextLen >= 1)
						{
							// Must not start with '_' or ' '
							if (data->Buf[0] == '_' || data->Buf[0] == ' ' || isDigit(data->Buf[0]) || !isSafeIdentifierChar(data->Buf[0]))
							{
								data->DeleteChars(0, 1);
							}
						}

						if (data->BufTextLen < 3) return 0;

						if (lastChar == ' ')
						{
							// Block double whitespaces
							std::string_view str(data->Buf);
							if (const size_t doubleSpacePos = str.find("  "); doubleSpacePos != std::string::npos)
							{
								data->DeleteChars(doubleSpacePos, 1);
							}

							return 1;
						}
						if (!isSafeIdentifierChar(lastChar))
						{
							data->DeleteChars(lastCharPos, 1);
						}

						return 0;
					};

					ImGui::InputText("##inputName", buffer, 127, inputTextFlags, validateName);

					UI::DrawItemActivityOutline(2.5f, true, Colors::Theme::accent);


					if (ImGui::IsItemDeactivatedAfterEdit() && buffer[0])
					{
						if (m_Model->IsGraphInputNameValid(buffer))
						{
							// Rename item in the list
							newName = buffer;
							newName = choc::text::trim(newName);
							m_Model->GetInputs().Remove(oldName);
							m_Model->GetInputs().Set(newName, value);

							m_SelectedInputOutput = buffer;

							m_Model->OnGraphInputNameChanged(oldName, newName);
						}
						else
						{
							// TODO: show some informative warning
						}
					}
				}

				// Type & Value
				{
					std::string typeName;
					int32_t selected = 0;

					static std::vector<std::string> types{ "Float", "Int", "Bool", "String", "WaveAsset" }; // TODO: Function/Event/Trigger

					choc::value::Type type = value.getType();
					choc::value::Type arrayType;

					bool isArrayOrVector = false;

					if (value.isArray())
					{
						arrayType = type;
						isArrayOrVector = true;
						type = type.getElementType();
					}

					if (type.isPrimitive() || type.isString())
					{
						if (type.isFloat())   selected = 0;
						else if (type.isInt32())   selected = 1;
						else if (type.isBool())    selected = 2;
						else if (type.isString())  selected = 3;
						else if (type.isInt64())   selected = 4;

						else AL_CORE_ERROR("Invalid type of Graph Input!");
					}
					else
					{
						AL_CORE_ERROR("Invalid type of Graph Input!");
					}

					auto createValueFromSelectedIndex = [](int32_t index)
					{
						if (index == 0) return choc::value::Value(0.0f);
						if (index == 1) return choc::value::Value(static_cast<int32_t>(0));
						if (index == 2) return choc::value::Value(false);
						if (index == 3) return choc::value::Value(std::string());
						if (index == 4) return choc::value::Value(int64_t());

						return choc::value::Value();
					};


					// Change the type the value, or the type of array element
					ImGui::SetCursorPosX(0.0f);

					constexpr float checkboxWidth = 84.0f;
					ImGui::BeginChildFrame(ImGui::GetID("TypeRegion"), ImVec2(ImGui::GetContentRegionAvail().x - checkboxWidth, ImGui::GetFrameHeight() * 1.4f), ImGuiWindowFlags_NoBackground);
					ImGui::Columns(2);

					auto getColourForType = [&](int optionNumber)
					{
<<<<<<< HEAD
						return GetTypeColor(createValueFromSelectedIndex(optionNumber));
=======
						return GetTypeColour(createValueFromSelectedIndex(optionNumber));
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
					};

					if (UI::PropertyDropdown("Type", types, static_cast<int32_t>(types.size()), &selected, getColourForType))
					{
						choc::value::Value newValue = createValueFromSelectedIndex(selected);

						if (isArrayOrVector)
						{
							choc::value::Value arrayValue = choc::value::createArray(value.size(), [&](uint32_t i) { return choc::value::Value(newValue.getType()); });

							m_Model->GetInputs().Set(newName, arrayValue);
						}
						else
						{
							m_Model->GetInputs().Set(newName, newValue);
						}

						m_Model->OnGraphInputTypeChanged(newName);
					}
					UI::DrawItemActivityOutline(2.5f, false);
					ImGui::EndColumns();
					ImGui::EndChildFrame();

					// Update value handle in case type or name has changed
					value = m_Model->GetInputs().GetValue(newName);
					isArrayOrVector = value.isArray();

					// Switch between Array vs Value

					ImGui::SameLine(0.0f, 0.0f);
					UI::ShiftCursorY(3);

					bool isArray = value.isArray();
					if (ImGui::Checkbox("Is Array", &isArray))
					{
						if (isArray) // Became array
						{
							choc::value::Value arrayValue = choc::value::createEmptyArray();
							arrayValue.addArrayElement(value);

							m_Model->GetInputs().Set(newName, arrayValue);
							isArrayOrVector = true;
							value = arrayValue;
						}
						else // Became simple
						{
							auto newValue = choc::value::Value(value.getType().getElementType());

							m_Model->GetInputs().Set(newName, newValue);
							isArrayOrVector = false;
							value = newValue;
						}

						m_Model->OnGraphInputTypeChanged(newName);
					}

					UI::DrawItemActivityOutline(2.5f, true);

					ImGui::Unindent();

					ImGui::Dummy(ImVec2(panelWidth, 10.0f));

					// Assign default value to the Value or Array elements

					auto valueEditField = [](const char* label, choc::value::ValueView& valueView, bool* removeButton = nullptr)
					{
						ImGui::Text(label);
						ImGui::NextColumn();
						ImGui::PushItemWidth(-ImGui::GetFrameHeight());

						bool changed = false;
						const std::string id = "##" + std::string(label);

						if (valueView.isFloat())
						{
							float v = valueView.get<float>();
							if (ImGui::DragFloat(id.c_str(), &v, 0.01f, 0.0f, 0.0f, "%.2f"))
							{
								valueView.set(v);
								changed = true;
							}

						}
						else if (valueView.isInt32())
						{
							int32_t v = valueView.get<int32_t>();
							if (ImGui::DragInt(id.c_str(), &v, 0.1f, 0, 0))
							{
								valueView.set(v);
								changed = true;
							}
						}
						else if (valueView.isBool())
						{
							bool v = valueView.get<bool>();
							if (ImGui::Checkbox(id.c_str(), &v))
							{
								valueView.set(v);
								changed = true;
							}
						}
						else if (valueView.isString())
						{
							const auto v = valueView.get<std::string>();

							static char buffer[128]{};
							memset(buffer, 0, sizeof(buffer));
							memcpy(buffer, v.data(), std::min(v.size(), sizeof(buffer)));

							constexpr auto inputTextFlags = ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue;
							ImGui::InputText(id.c_str(), buffer, 127, inputTextFlags);

							if (ImGui::IsItemDeactivatedAfterEdit())
							{
								valueView.set(std::string(buffer));
								changed = true;
							}
						}
						else if (valueView.isInt64()) // AssetHandle
						{
							ImGui::PushID((id + "AssetReference").c_str());

							AssetHandle selected = 0;
							Ref<AudioFile> asset;

							selected = static_cast<uint64_t>(valueView.get<int64_t>());

							if (AssetManager::IsAssetHandleValid(selected))
							{
								asset = AssetManager::GetAsset<AudioFile>(selected);
							}
							// TODO: get supported asset type from the pin
							//		Initialize choc::Value class object with correct asset type using helper function
							bool assetDropped = false;
							if (UI::AssetReferenceDropTargetButton(id.c_str(), asset, AssetType::Audio, assetDropped))
							{
								ImGui::OpenPopup((id + "GraphInputWaveAssetPopup").c_str());
							}

							if (assetDropped)
							{
								valueView.set(static_cast<int64_t>(selected));
								changed = true;
							}

							bool clear = false;
							if (UI::Widgets::AssetSearchPopup((id + "GraphInputWaveAssetPopup").c_str(), AssetType::Audio, selected, &clear))
							{
								if (clear)
								{
									selected = 0;
									valueView.set(static_cast<int64_t>(0));
								}
								else
								{
									valueView.set(static_cast<int64_t>(selected));
								}

								changed = true;
							}

							ImGui::PopID();
						}
						else
						{
							AL_CORE_ERROR("Invalid type of Graph Input!");
						}

						UI::DrawItemActivityOutline(2.5f, true, Colors::Theme::accent);

						ImGui::PopItemWidth();

						if (removeButton != nullptr)
						{
							ImGui::SameLine();

							ImGui::PushID((id + "removeButton").c_str());

							if (ImGui::SmallButton("x"))
							{
								*removeButton = true;
							}

							ImGui::PopID();
						}

						ImGui::NextColumn();

						return changed;
					};


					ImGui::GetWindowDrawList()->AddRectFilled(
						ImGui::GetCursorScreenPos() - ImVec2(0.0f, 2.0f),
						ImGui::GetCursorScreenPos() + ImVec2(panelWidth, ImGui::GetTextLineHeightWithSpacing()),
						ImColor(ImGui::GetStyle().Colors[ImGuiCol_HeaderActive]), 2.5f);

					ImGui::Spacing(); ImGui::SameLine(); UI::ShiftCursorY(2.0f);
					ImGui::Text("Default Value");

					ImGui::Spacing();
					ImGui::Dummy(ImVec2(panelWidth, 4.0f));

					ImGui::Indent();

					if (!isArrayOrVector)
					{
						ImGui::Columns(2);
						if (valueEditField("Value", value.getViewReference()))
						{
							m_Model->GetInputs().Set(newName, value);
							m_Model->OnGraphInputValueChanged(newName);
						}
						ImGui::EndColumns();
					}
					else // Array
					{
						ImGui::BeginHorizontal("ArrayElementsInfo", { ImGui::GetContentRegionAvail().x, 0.0f });
						uint32_t size = value.size();
						ImGui::Text((std::to_string(size) + " Array elements").c_str());

						ImGui::Spring();

						//? For now limiting max number of elements in array to fit into
						//? choc's small vector optimization and to prevent large amount
						//? of data being copied to SoundGraph player
						const bool reachedMaxArraySize = value.size() >= 32;
						if (reachedMaxArraySize)
						{
							ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
							ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
						}

						bool changed = false;
						bool invalidatePlayer = false;

						if (ImGui::SmallButton("Add Element"))
						{
							value.addArrayElement(choc::value::Value(value.getType().getElementType()));

							changed = true;
							invalidatePlayer = true;
						}

						if (reachedMaxArraySize)
						{
							ImGui::PopItemFlag(); // ImGuiItemFlags_Disabled
							ImGui::PopStyleColor(); // ImGuiCol_Text
						}

						ImGui::Spring(0.0f, 4.0f);
						ImGui::EndHorizontal();

						ImGui::Spacing();

						ImGui::Columns(2);

						int indexToRemove = -1;
						UI::PushID();
						for (uint32_t i = 0; i < value.size(); ++i)
						{
							choc::value::ValueView vv = value[i];

							bool removeThis = false;
							if (valueEditField(("[ " + std::to_string(i) + " ]").c_str(), vv, &removeThis))
							{
								changed = true;
							}

							if (value.size() > 1 && removeThis) indexToRemove = i;
						}
						UI::PopID();

						if (indexToRemove >= 0)
						{
							bool skipIteration = false;
							value = choc::value::createArray(value.size() - 1, [&value, &skipIteration, indexToRemove](uint32_t i)
							 {
								 if (!skipIteration)
								 {
									 skipIteration = i == indexToRemove;
								 }
								 return skipIteration ? value[i + 1] : value[i];
							 });

							changed = true;
							invalidatePlayer = true;
						}

						if (invalidatePlayer)
						{
							m_Model->InvalidatePlayer();
						}

						if (changed)
						{
							m_Model->GetInputs().Set(newName, value);
							m_Model->OnGraphInputValueChanged(newName);
						}

						ImGui::EndColumns();
					}
					// TODO: invalidate connections that were using this input

					ImGui::Unindent();
				}
			}

			//? DBG Info
			ImGui::Dummy(ImVec2(panelWidth, 40.0f));
			ImGui::BeginHorizontal("##debug");
			ImGui::Checkbox("Show IDs", &m_ShowNodeIDs);
			ImGui::EndHorizontal();
		}
		ImGui::End();
	}

<<<<<<< HEAD
	ImColor SoundGraphNodeGraphEditor::GetTypeColor(const choc::value::Value& v)
=======
	ImColor SoundGraphNodeGraphEditor::GetTypeColour(const choc::value::Value& v)
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
	{
		const choc::value::Type type = v.isArray() ? v.getType().getElementType() : v.getType();

		if (v.isObject() && v.hasObjectMember("Type"))
		{
			AL_CORE_WARN("Found pin with custom type {}, need to handle it!", v["Type"].getString());
		}
		else if (type.isFloat())  return GetIconColor(PinType::Float);
		else if (type.isInt32())  return GetIconColor(PinType::Int);
		else if (type.isBool())   return GetIconColor(PinType::Bool);
		else if (type.isString()) return GetIconColor(PinType::String);
		else if (type.isInt64())  return GetIconColor(PinType::Object); // AssetHandle
		else					  return ImColor(220, 220, 220, 255);
	}

	std::pair<PinType, StorageKind> SoundGraphNodeGraphEditor::GetPinTypeAndStorageKindForValue(const choc::value::Value& v)
	{
		PinType pinType;
		const bool isArray = v.isArray();
		const auto type = isArray ? v.getType().getElementType() : v.getType();

		if (v.isObject() && v.hasObjectMember("Type"))
		{
			AL_CORE_WARN("Found pin with custom type {}, need to handle it!", v["Type"].getString());
		}
		else if (type.isFloat())  pinType = PinType::Float;
		else if (type.isInt32())    pinType = PinType::Int;
		else if (type.isBool())   pinType = PinType::Bool;
		else if (type.isString()) pinType = PinType::String;
		else if (type.isInt64())  pinType = PinType::Object; // AssetHandle

		else AL_CORE_ASSERT(false);

		return { pinType, isArray ? StorageKind::Array : StorageKind::Value };
	}
}
